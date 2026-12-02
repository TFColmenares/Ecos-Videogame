#include "ecos/world/Levels.hpp"

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <string>

#include "ecos/world/ArchiveLevel.hpp"

namespace ecos::levels {
namespace {

constexpr EnemyBehavior aggressiveEnemy() {
    EnemyBehavior behavior;
    behavior.patrolSpeed = 100.f;
    behavior.investigateSpeed = 155.f;
    behavior.chaseSpeed = 208.f;
    behavior.returnSpeed = 120.f;
    behavior.hearingThreshold = 2.f;
    behavior.catchRadius = 76.f;
    behavior.loseChaseDistance = 390.f;
    behavior.searchDuration = 8.f;
    behavior.searchRadiusScale = 1.35f;
    return behavior;
}

constexpr EnemyBehavior groupEnemy(float difficulty) {
    auto behavior = aggressiveEnemy();
    behavior.patrolSpeed = 104.f + 6.f * difficulty;
    behavior.investigateSpeed = 160.f + 6.f * difficulty;
    behavior.chaseSpeed = 220.f + 8.f * difficulty;
    behavior.returnSpeed = 124.f + 5.f * difficulty;
    behavior.hearingThreshold = 1.85f - 0.27f * difficulty;
    behavior.catchRadius = 80.f + 7.f * difficulty;
    behavior.loseChaseDistance = 405.f + 21.f * difficulty;
    behavior.searchDuration = 8.5f + 0.7f * difficulty;
    behavior.searchRadiusScale = 1.38f + 0.045f * difficulty;
    return behavior;
}

std::vector<sf::Vector2f> patrol(std::initializer_list<sf::Vector2i> tiles) {
    std::vector<sf::Vector2f> points;
    points.reserve(tiles.size());
    for (const auto tile : tiles) points.push_back(archive::tileCenter(tile));
    return points;
}

constexpr std::array<sf::Vector2i, 10> kNexoKeySlots{{
    {3, 2}, {6, 2}, {10, 3}, {14, 5}, {18, 3}, {22, 2},
    {26, 3}, {19, 6}, {30, 5}, {32, 3}
}};
constexpr std::array<sf::Vector2i, 15> kNexoSwitchSlots{{
    {3, 16}, {8, 16}, {13, 16}, {18, 16}, {23, 16},
    {6, 18}, {11, 18}, {16, 18}, {21, 18}, {26, 18},
    {4, 22}, {9, 22}, {14, 22}, {20, 22}, {30, 22}
}};

const std::array<Definition, kLabels.size()> kDefinitions{{
    {"test_room.txt", L"Ecos - Sala de prueba", {2, 2}, {5, 2},
     {{7, 7}, {12, 8}, {17, 7}}, '1', '2',
     {patrol({{4, 12}, {12, 12}})},
     {{6, 11}, {10, 13}, {13, 11}, {20, 13}, {22, 11}}, kStandardEnemyBehavior},
    {archive::kMapFile, L"Ecos - Archivo subterr\u00e1neo", archive::kSpawn, archive::kKey,
     {archive::kSwitches.begin(), archive::kSwitches.end()}, archive::kKeyDoor, archive::kPuzzleDoor, {archive::patrolPoints()},
     {{8, 15}, {16, 14}, {26, 16}, {6, 10}, {14, 15}, {24, 14}, {29, 16}, {19, 18}},
     kStandardEnemyBehavior},
    {"subestacion.txt", L"Ecos - Subestaci\u00f3n", {3, 3}, {17, 2},
     {{28, 11}, {4, 10}, {26, 19}}, '1', '2',
     {patrol({{5, 15}, {8, 10}, {16, 10}, {24, 14}, {29, 16}, {27, 20}, {17, 19}, {7, 20}})},
     {{3, 13}, {10, 16}, {16, 13}, {20, 8}, {23, 18}, {30, 14}, {31, 20}, {14, 19}, {6, 21}, {29, 9}},
     aggressiveEnemy()},
    {"bodega.txt", L"Ecos - Bodega", {3, 2}, {13, 4},
     {{21, 10}, {6, 12}, {14, 17}}, '1', '2',
     {patrol({{6, 16}, {5, 10}, {13, 11}, {12, 17}}),
      patrol({{23, 16}, {26, 13}, {19, 9}, {17, 15}})},
     {{9, 15}, {13, 10}, {19, 17}, {24, 14}, {23, 9}, {7, 17}}, groupEnemy(0.f)},
    {"tuneles.txt", L"Ecos - T\u00faneles", {27, 2}, {20, 5},
     {{10, 9}, {25, 13}, {8, 18}}, '1', '2',
     {patrol({{7, 15}, {12, 10}, {21, 10}, {18, 17}}),
      patrol({{24, 17}, {26, 12}, {20, 14}, {13, 18}})},
     {{6, 11}, {13, 13}, {21, 15}, {23, 18}, {9, 17}, {17, 9}, {26, 10}}, groupEnemy(1.f)},
    {"reactor.txt", L"Ecos - Reactor", {3, 2}, {16, 3},
     {{22, 9}, {5, 13}, {24, 17}}, '1', '2',
     {patrol({{4, 15}, {7, 9}, {14, 10}, {10, 18}}),
      patrol({{26, 17}, {28, 12}, {20, 10}, {19, 18}})},
     {{7, 12}, {11, 10}, {19, 9}, {22, 15}, {28, 16}, {24, 18}, {10, 16}, {16, 17}}, groupEnemy(2.f)},
    {"cisterna.txt", L"Ecos - Cisterna", {29, 2}, {18, 4},
     {{5, 10}, {25, 12}, {14, 18}}, '1', '2',
     {patrol({{6, 17}, {3, 12}, {10, 10}, {11, 18}}),
      patrol({{17, 16}, {14, 11}, {20, 9}, {21, 19}}),
      patrol({{27, 17}, {30, 11}, {24, 10}, {29, 19}})},
     {{4, 14}, {9, 16}, {14, 12}, {18, 19}, {21, 14}, {25, 18}, {28, 10}, {29, 15}}, groupEnemy(3.f)},
    {"fundicion.txt", L"Ecos - Fundici\u00f3n", {4, 2}, {19, 3},
     {{26, 9}, {8, 14}, {23, 19}}, '1', '2',
     {patrol({{5, 18}, {5, 11}, {10, 10}, {13, 16}}),
      patrol({{18, 18}, {15, 13}, {19, 9}, {21, 16}}),
      patrol({{28, 19}, {30, 11}, {24, 12}, {26, 16}})},
     {{8, 17}, {13, 12}, {16, 10}, {19, 16}, {20, 19}, {25, 13}, {30, 15}, {28, 20}, {6, 20}}, groupEnemy(4.f)},
    {"nexo.txt", L"Ecos - Nexo", {29, 2}, kNexoKeySlots.front(),
     {kNexoSwitchSlots.begin(), kNexoSwitchSlots.begin() + 5}, '1', '2',
     {patrol({{6, 5}, {11, 3}, {17, 5}, {23, 3}}),
      patrol({{26, 12}, {4, 12}, {13, 9}, {21, 14}}),
      patrol({{5, 20}, {13, 18}, {25, 21}, {29, 17}})},
     {{13, 6}, {26, 8}, {11, 12}, {19, 14}, {6, 16}, {10, 20}, {26, 22}},
     groupEnemy(5.f)}
}};

}  // namespace

NexoLayout makeNexoLayout(std::mt19937& random) {
    auto switches = kNexoSwitchSlots;
    std::shuffle(switches.begin(), switches.end(), random);
    std::uniform_int_distribution<std::size_t> chooseKey(0, kNexoKeySlots.size() - 1);
    return {kNexoKeySlots[chooseKey(random)], {switches.begin(), switches.begin() + 5}, {}};
}

void shiftNexoWalls(TileMap& map, NexoLayout& layout,
                    const std::vector<sf::FloatRect>& occupied, std::mt19937& random) {
    // Las casillas candidatas estan separadas por pasillos en las cuatro habitaciones.
    constexpr std::array<std::array<int, 3>, 4> rows{{{2, 4, 0}, {9, 11, 13},
                                                     {17, 19, 21}, {25, 27, 29}}};
    std::vector<sf::Vector2i> nextWalls;
    for (const auto& room : rows) {
        std::vector<sf::Vector2i> choices;
        for (const int y : room) {
            if (y == 0) continue;
            for (int x = 4; x <= 32; x += 4) {
                const sf::Vector2i tile{x, y};
                if (std::find(layout.movingWalls.begin(), layout.movingWalls.end(), tile) !=
                    layout.movingWalls.end()) continue;

                const sf::Vector2f size{TileMap::kTileSize, TileMap::kTileSize};
                const sf::FloatRect bounds(archive::tileCenter(tile) - size * 0.5f, size);
                const bool touchesActor = std::any_of(occupied.begin(), occupied.end(),
                    [&](const sf::FloatRect& actor) { return bounds.findIntersection(actor).has_value(); });
                if (!touchesActor) choices.push_back(tile);
            }
        }

        std::shuffle(choices.begin(), choices.end(), random);
        const auto count = std::min<std::size_t>(5, choices.size());
        nextWalls.insert(nextWalls.end(), choices.begin(), choices.begin() + count);
    }

    for (const auto wall : layout.movingWalls) map.setInteriorWall(wall, false);
    for (const auto wall : nextWalls) map.setInteriorWall(wall, true);
    layout.movingWalls = std::move(nextWalls);
}

const Definition& definition(std::size_t index) {
    return kDefinitions.at(index);
}

TileMap loadMap(const Definition& level) {
    const std::string path = std::string(ECOS_ASSETS_DIR) + "/maps/" + level.mapFile;
    TileMap map;
    if (!map.loadFromFile(path)) throw std::runtime_error("No se pudo cargar el mapa: " + path);
    return map;
}

}  // namespace ecos::levels
