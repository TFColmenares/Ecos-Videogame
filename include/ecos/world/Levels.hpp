#pragma once

#include <array>
#include <cstddef>
#include <random>
#include <string_view>
#include <vector>

#include "ecos/enemy/Enemy.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos::levels {

inline constexpr std::array<std::string_view, 9> kLabels{
    "1  SALA DE PRUEBA", "2  ARCHIVO SUBTERRANEO", "3  SUBESTACION",
    "4  BODEGA", "5  TUNELES", "6  REACTOR",
    "7  CISTERNA", "8  FUNDICION", "9  NEXO"};

struct Definition {
    const char* mapFile;
    const wchar_t* windowTitle;
    sf::Vector2i spawn;
    sf::Vector2i key;
    std::vector<sf::Vector2i> switches;
    char keyDoor;
    char puzzleDoor;
    std::vector<std::vector<sf::Vector2f>> patrols;
    std::vector<sf::Vector2i> traps;
    EnemyBehavior enemy;
};

inline constexpr std::size_t kNexoIndex = kLabels.size() - 1;
inline constexpr float kNexoViewRadius = 2.5f * TileMap::kTileSize;
inline constexpr float kNexoWallInterval = 12.f;
inline constexpr float kNexoDecoyDelay = 5.f;
inline constexpr sf::Vector2i kNexoDecoyApproach{6, 6};
inline constexpr sf::Vector2i kNexoExit{31, 29};

struct NexoLayout {
    sf::Vector2i key;
    std::vector<sf::Vector2i> switches;
    std::vector<sf::Vector2i> movingWalls;
};

NexoLayout makeNexoLayout(std::mt19937& random);
void shiftNexoWalls(TileMap& map, NexoLayout& layout,
                    const std::vector<sf::FloatRect>& occupied, std::mt19937& random);

const Definition& definition(std::size_t index);
TileMap loadMap(const Definition& level);

}  // namespace ecos::levels
