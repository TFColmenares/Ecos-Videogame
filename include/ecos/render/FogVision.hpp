#pragma once

#include "ecos/render/EchoPulse.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {

inline constexpr float kCreatureDetectionRadius = 5.f * TileMap::kTileSize;

inline float creatureEchoVisibility(sf::Vector2f player, sf::Vector2f creature,
                                    const std::vector<EchoPulse>& echoes,
                                    float radius = kCreatureDetectionRadius) {
    const auto offset = creature - player;
    if (offset.x * offset.x + offset.y * offset.y >
        radius * radius) {
        return 0.f;
    }
    return strongestEchoAt(echoes, creature);
}

}  // namespace ecos
