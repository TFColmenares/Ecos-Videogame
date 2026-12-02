#pragma once

#include <SFML/System/Vector2.hpp>

namespace ecos {

class SoundSystem;

class SoundTrap {
public:
    explicit SoundTrap(sf::Vector2f position) : m_position(position) {}

    void update(sf::Vector2f playerPosition, SoundSystem& soundSystem);

private:
    static constexpr float kHalfSize = 22.f;
    static constexpr float kIntensity = 100.f;

    sf::Vector2f m_position;
    bool m_pressed = false;
};

}  // namespace ecos
