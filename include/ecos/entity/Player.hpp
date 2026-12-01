#pragma once

#include <SFML/System/Vector2.hpp>
#include <algorithm>
#include <vector>

namespace ecos {

class SceneRenderer;

class TileMap;

class Player {
public:
    Player() = default;
    explicit Player(sf::Vector2f spawnPosition) : m_position(spawnPosition) {}

    void handleInput();
    void update(float fixedDeltaTime, const TileMap& map);
    void render(const SceneRenderer& renderer) const;

    sf::Vector2f position() const { return m_position; }
    bool isMoving() const {
        return m_inputDirection.x != 0.f || m_inputDirection.y != 0.f;
    }

    bool hasKey(char doorId) const {
        return std::find(m_collectedKeys.begin(), m_collectedKeys.end(), doorId) !=
               m_collectedKeys.end();
    }
    void collectKey(char doorId) {
        if (!hasKey(doorId)) m_collectedKeys.push_back(doorId);
    }

private:
    void resolveAxis(sf::Vector2f& position, float delta, bool isXAxis,
                      const TileMap& map) const;

    sf::Vector2f m_position{160.f, 160.f};
    sf::Vector2f m_inputDirection{0.f, 0.f};
    std::vector<char> m_collectedKeys;


    static constexpr float kSpeed = 220.f;
    static constexpr float kHalfSize = 16.f;
};

}  // namespace ecos
