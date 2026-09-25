#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ecos/audio/SoundSystem.hpp"

using namespace ecos;

namespace {

// Test double: un listener que solo registra cuantas veces y con que
// intensidad fue notificado, para poder verificarlo en las pruebas.
class RecordingListener : public ISoundListener {
public:
    explicit RecordingListener(sf::Vector2f position) : m_position(position) {}

    sf::Vector2f soundListenerPosition() const override { return m_position; }

    void onSound(const SoundEvent& event, float perceivedIntensity) override {
        m_timesNotified++;
        m_lastEvent = event;
        m_lastPerceivedIntensity = perceivedIntensity;
    }

    sf::Vector2f m_position;
    int m_timesNotified = 0;
    SoundEvent m_lastEvent{};
    float m_lastPerceivedIntensity = 0.f;
};

}  // namespace

TEST_CASE("Un sonido en la posicion del listener se percibe a intensidad completa",
          "[audio][sound]") {
    const SoundEvent event{{100.f, 100.f}, 80.f, 200.f, SoundType::Footstep};
    const float perceived = SoundSystem::computePerceivedIntensity(event, {100.f, 100.f});
    REQUIRE(perceived == Catch::Approx(80.f));
}

TEST_CASE("Un sonido fuera de su radio no se percibe en absoluto", "[audio][sound]") {
    const SoundEvent event{{0.f, 0.f}, 80.f, 100.f, SoundType::Footstep};
    const float perceived = SoundSystem::computePerceivedIntensity(event, {150.f, 0.f});
    REQUIRE(perceived == 0.f);
}

TEST_CASE("La intensidad percibida decae linealmente con la distancia",
          "[audio][sound]") {
    const SoundEvent event{{0.f, 0.f}, 100.f, 200.f, SoundType::Echo};
    const float perceived = SoundSystem::computePerceivedIntensity(event, {100.f, 0.f});
    // A mitad del radio, deberia percibirse a la mitad de la intensidad.
    REQUIRE(perceived == Catch::Approx(50.f));
}

TEST_CASE("SoundSystem notifica solo a los listeners suscritos dentro del radio",
          "[audio][sound]") {
    SoundSystem soundSystem;
    RecordingListener nearListener({10.f, 0.f});
    RecordingListener farListener({1000.f, 0.f});

    soundSystem.subscribe(&nearListener);
    soundSystem.subscribe(&farListener);

    soundSystem.emit({0.f, 0.f}, /*intensity=*/50.f, /*radius=*/100.f, SoundType::Echo);

    REQUIRE(nearListener.m_timesNotified == 1);
    REQUIRE(farListener.m_timesNotified == 0);
}

TEST_CASE("Un listener desuscrito deja de recibir notificaciones", "[audio][sound]") {
    SoundSystem soundSystem;
    RecordingListener listener({10.f, 0.f});

    soundSystem.subscribe(&listener);
    soundSystem.unsubscribe(&listener);

    soundSystem.emit({0.f, 0.f}, 50.f, 100.f, SoundType::Echo);

    REQUIRE(listener.m_timesNotified == 0);
}