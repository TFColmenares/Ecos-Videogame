#pragma once

#include <SFML/Graphics.hpp>

namespace ecos {

class TileMap;

class Player {
public:
    Player();

    void handleInput();
    void update(float fixedDeltaTime, const TileMap& map);
    void render(sf::RenderWindow& window) const;

    sf::Vector2f position() const { return m_position; }
    bool isMoving() const {
        return m_inputDirection.x != 0.f || m_inputDirection.y != 0.f;
    }

private:
    void resolveAxis(sf::Vector2f& position, float delta, bool isXAxis,
                      const TileMap& map) const;

    sf::Vector2f m_position{160.f, 160.f};
    sf::Vector2f m_inputDirection{0.f, 0.f};

    mutable sf::RectangleShape m_shape;

    static constexpr float kSpeed = 220.f;
    static constexpr float kHalfSize = 16.f;
};

}  // namespace ecos