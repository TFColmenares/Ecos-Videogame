#pragma once

#include <array>
#include <vector>

#include "ecos/world/TileMap.hpp"

namespace ecos::archive {

inline constexpr char kMapFile[] = "archivo_subterraneo.txt";
inline constexpr char kKeyDoor = '1';
inline constexpr char kPuzzleDoor = '2';

inline constexpr sf::Vector2i kSpawn{3, 3};
inline constexpr sf::Vector2i kKey{16, 3};
inline constexpr std::array<sf::Vector2i, 3> kSwitches{{{17, 11}, {29, 17}, {3, 13}}};
inline constexpr sf::Vector2i kExit{29, 22};

constexpr sf::Vector2f tileCenter(sf::Vector2i tile) {
    return {(tile.x + 0.5f) * TileMap::kTileSize, (tile.y + 0.5f) * TileMap::kTileSize};
}

TileMap loadMap();
std::vector<sf::Vector2f> patrolPoints();

}  // namespace ecos::archive
