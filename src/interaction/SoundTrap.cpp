#include "ecos/interaction/SoundTrap.hpp"

#include <cmath>

#include "ecos/audio/SoundSystem.hpp"

namespace ecos {

void SoundTrap::update(sf::Vector2f playerPosition, SoundSystem& soundSystem) {
    const auto offset = playerPosition - m_position;
    const bool pressed = std::abs(offset.x) <= kHalfSize && std::abs(offset.y) <= kHalfSize;

    const bool activated = pressed && !m_pressed;
    m_pressed = pressed;
    if (activated) {
        soundSystem.emit(m_position, kIntensity, 0.f, SoundType::Trap);
    }
}

}  // namespace ecos
