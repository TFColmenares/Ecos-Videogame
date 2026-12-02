#pragma once

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include "ecos/world/TileMap.hpp"

namespace ecos {

inline constexpr float kTerrainVisibilityRadius = 6.f * TileMap::kTileSize;

inline float distanceToTileSquared(sf::Vector2f origin, sf::Vector2f center, float halfTile) {
    const auto offset = center - origin;
    const float dx = std::max(0.f, std::abs(offset.x) - halfTile);
    const float dy = std::max(0.f, std::abs(offset.y) - halfTile);
    return dx * dx + dy * dy;
}

class EchoPulse {
public:
    static constexpr float kRange = kTerrainVisibilityRadius;

    explicit EchoPulse(sf::Vector2f origin, float range = kRange) : m_origin(origin), m_range(range) {}

    void advance(float deltaTime) { m_age += deltaTime; }
    bool expired() const { return m_age >= kTravelTime + kHoldTime + kFadeTime; }
    sf::Vector2f origin() const { return m_origin; }
    float waveRadius() const { return waveProgress() * m_range; }
    float waveOpacity() const { return 1.f - waveProgress(); }

    float visibilityAt(sf::Vector2f center, float halfTile) const {
        // La onda alcanza primero el borde mas cercano de la casilla.
        const float distance = std::sqrt(distanceToTileSquared(m_origin, center, halfTile));
        if (distance > waveRadius()) return 0.f;

        const float timeSinceHit = m_age - distance * kTravelTime / m_range;
        return std::clamp(1.f - (timeSinceHit - kHoldTime) / kFadeTime, 0.f, 1.f);
    }

private:
    float waveProgress() const { return std::min(m_age / kTravelTime, 1.f); }

    static constexpr float kTravelTime = 0.6f;
    static constexpr float kHoldTime = 1.0f;
    static constexpr float kFadeTime = 0.45f;

    sf::Vector2f m_origin;
    float m_range;
    float m_age = 0.f;
};

inline float strongestEchoAt(const std::vector<EchoPulse>& echoes, sf::Vector2f position,
                             float halfTile = 0.f) {
    float visibility = 0.f;
    for (const EchoPulse& echo : echoes) {
        visibility = std::max(visibility, echo.visibilityAt(position, halfTile));
    }
    return visibility;
}

}  // namespace ecos
