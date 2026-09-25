#include "ecos/audio/SoundSystem.hpp"

#include <algorithm>
#include <cmath>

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
        const float perceived =
            computePerceivedIntensity(event, listener->soundListenerPosition());
        if (perceived > 0.f) {
            listener->onSound(event, perceived);
        }
    }
}

void SoundSystem::emit(sf::Vector2f position, float intensity, float radius, SoundType type) {
    emit(SoundEvent{position, intensity, radius, type});
}

float SoundSystem::computePerceivedIntensity(const SoundEvent& event,
                                              sf::Vector2f listenerPosition) {
    if (event.radius <= 0.f) return 0.f;

    const sf::Vector2f offset = listenerPosition - event.position;
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);

    if (distance >= event.radius) return 0.f;

    const float falloff = 1.f - (distance / event.radius);
    return event.intensity * falloff;
}

}  // namespace ecos