#include <catch2/catch_test_macros.hpp>

#include <string_view>

#include "ecos/audio/SoundSystem.hpp"
#include "ecos/core/Time.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/interaction/SoundTrap.hpp"
#include "ecos/world/TileMap.hpp"

using namespace ecos;

namespace {

class TrapListener : public ISoundListener {
public:
    sf::Vector2f soundListenerPosition() const override { return {5000.f, 5000.f}; }

    void onSound(const SoundEvent& event, float perceivedIntensity) override {
        lastEvent = event;
        lastIntensity = perceivedIntensity;
        ++received;
    }

    SoundEvent lastEvent{};
    float lastIntensity = 0.f;
    int received = 0;
};

}  // namespace

TEST_CASE("La placa sonora se activa una vez por pisada y llega a distancia ilimitada",
          "[interaction][trap]") {
    const sf::Vector2f center{160.f, 160.f};
    SoundTrap trap(center);
    SoundSystem sound;
    TrapListener listener;
    sound.subscribe(&listener);

    const sf::Vector2f outside{128.f, 160.f};
    trap.update(outside, sound);
    REQUIRE(listener.received == 0);

    trap.update({150.f, 162.f}, sound);
    REQUIRE(listener.received == 1);
    REQUIRE(listener.lastEvent.type == SoundType::Trap);
    REQUIRE(listener.lastEvent.position == center);
    REQUIRE(listener.lastIntensity == listener.lastEvent.intensity);
    REQUIRE(listener.lastIntensity > 0.f);

    trap.update(center, sound);
    REQUIRE(listener.received == 1);
    trap.update(outside, sound);
    trap.update(center, sound);
    REQUIRE(listener.received == 2);
}

TEST_CASE("Una trampa interrumpe la persecucion y el enemigo la alcanza rodeando paredes",
          "[enemy][trap]") {
    TileMap map;
    REQUIRE(map.loadFromString(
        "#################\n"
        "#......#........#\n"
        "#......#........#\n"
        "#...............#\n"
        "#################\n"));

    const sf::Vector2f start{96.f, 96.f};
    const sf::Vector2f target{928.f, 96.f};
    Enemy enemy({start});
    SoundSystem sound;
    sound.setTileMap(&map);
    sound.subscribe(&enemy);

    enemy.update(kFixedTimeStep, start, map);
    REQUIRE(enemy.isChasing());

    sound.emit(target, 100.f, 400.f, SoundType::Echo);
    REQUIRE(enemy.isChasing());

    SoundTrap trap(target);
    trap.update(target, sound);
    REQUIRE(std::string_view(enemy.currentStateName()) == "INVESTIGATING");
    enemy.update(kFixedTimeStep, enemy.position(), map);
    REQUIRE_FALSE(enemy.isChasing());

    sound.emit(enemy.position(), 100.f, 400.f, SoundType::Echo);

    const sf::Vector2f farPlayer{5000.f, 5000.f};
    for (int tick = 0; tick < 900 && std::string_view(enemy.currentStateName()) == "INVESTIGATING";
         ++tick) {
        enemy.update(kFixedTimeStep, farPlayer, map);
        const auto cell = map.worldToTile(enemy.position());
        REQUIRE_FALSE(map.isWallAt(cell.x, cell.y));
    }
    REQUIRE(std::string_view(enemy.currentStateName()) == "SEARCHING");
    REQUIRE((enemy.position() - target).length() <= Enemy::kArriveEpsilon);

    enemy.update(kFixedTimeStep, enemy.position(), map);
    REQUIRE(enemy.isChasing());
}
