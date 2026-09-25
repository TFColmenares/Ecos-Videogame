#pragma once

#include "ecos/audio/ISoundListener.hpp"

namespace ecos {

// Listener temporal para probar el SoundSystem antes de que exista el
// enemigo (Etapa 6). Se coloca en un punto fijo del mundo y recuerda el
// ultimo sonido que percibio, para poder visualizarlo o revisarlo.
// Se reemplaza por Enemy cuando este implemente ISoundListener de verdad.
class DebugSoundListener : public ISoundListener {
public:
    explicit DebugSoundListener(sf::Vector2f position) : m_position(position) {}

    sf::Vector2f soundListenerPosition() const override { return m_position; }

    void onSound(const SoundEvent& event, float perceivedIntensity) override {
        m_lastEvent = event;
        m_lastPerceivedIntensity = perceivedIntensity;
        m_hasHeardSomething = true;
    }

    sf::Vector2f position() const { return m_position; }
    bool hasHeardSomething() const { return m_hasHeardSomething; }
    float lastPerceivedIntensity() const { return m_lastPerceivedIntensity; }

    // Se llama antes de emitir un nuevo sonido, para no seguir "oyendo"
    // el evento del frame anterior.
    void clear() { m_hasHeardSomething = false; }

private:
    sf::Vector2f m_position;
    SoundEvent m_lastEvent{};
    float m_lastPerceivedIntensity = 0.f;
    bool m_hasHeardSomething = false;
};

}  // namespace ecos