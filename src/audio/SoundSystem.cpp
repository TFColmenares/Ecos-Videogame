#include "ecos/audio/SoundSystem.hpp"

#include <algorithm>
#include <cmath>

#include "ecos/world/TileMap.hpp"

namespace ecos {

void SoundSystem::subscribe(ISoundListener* listener) {
    if (listener == nullptr) return;
    m_listeners.push_back(listener);
}

void SoundSystem::unsubscribe(ISoundListener* listener) {
    m_listeners.erase(std::remove(m_listeners.begin(), m_listeners.end(), listener),
                       m_listeners.end());
}

void SoundSystem::emit(const SoundEvent& event) {
    for (ISoundListener* listener : m_listeners) {
        // Una trampa no necesita calcular el recorrido del sonido por el mapa.
        const float distance = event.type == SoundType::Trap
                                   ? 0.f
                                   : distanceTo(event.position, listener->soundListenerPosition());
        const float perceived = computeFalloff(event, distance);
        if (perceived > 0.f) {
            listener->onSound(event, perceived);
        }
    }
}

void SoundSystem::emit(sf::Vector2f position, float intensity, float radius, SoundType type) {
    emit(SoundEvent{position, intensity, radius, type});
}

float SoundSystem::distanceTo(sf::Vector2f from, sf::Vector2f to) const {
    if (m_tileMap != nullptr) {
        return m_tileMap->soundDistance(from, to);
    }
    const sf::Vector2f offset = to - from;
    return std::sqrt(offset.x * offset.x + offset.y * offset.y);
}

float SoundSystem::computeFalloff(const SoundEvent& event, float distance) {
    if (event.type == SoundType::Trap) return event.intensity;
    if (event.radius <= 0.f) return 0.f;
    if (distance >= event.radius) return 0.f;
    return event.intensity * (1.f - distance / event.radius);
}

float SoundSystem::computePerceivedIntensity(const SoundEvent& event,
                                              sf::Vector2f listenerPosition) {
    const sf::Vector2f offset = listenerPosition - event.position;
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
    return computeFalloff(event, distance);
}

}  // namespace ecos