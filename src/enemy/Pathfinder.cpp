#include "ecos/enemy/Pathfinder.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

#include "ecos/world/TileMap.hpp"

namespace ecos {

namespace {

float heuristic(sf::Vector2i a, sf::Vector2i b) {
    // Distancia Manhattan: nunca sobreestima el costo real (solo hay
    // movimiento en 4 direcciones), por lo que A* sigue garantizando
    // la ruta optima con esta heuristica.
    return static_cast<float>(std::abs(a.x - b.x) + std::abs(a.y - b.y)) * TileMap::kTileSize;
}

}  // namespace

std::optional<std::vector<sf::Vector2f>> Pathfinder::findPath(const TileMap& map,
                                                                sf::Vector2f from,
                                                                sf::Vector2f to) {
    const sf::Vector2i start = map.worldToTile(from);
    const sf::Vector2i goal = map.worldToTile(to);

    if (map.isWallAt(start.x, start.y) || map.isWallAt(goal.x, goal.y)) {
        return std::nullopt;
    }
    if (start == goal) {
        return std::vector<sf::Vector2f>{};
    }

    const int width = map.width();
    const int cellCount = width * map.height();
    const int startIndex = start.y * width + start.x;
    const int goalIndex = goal.y * width + goal.x;

    std::vector<float> gScore(static_cast<std::size_t>(cellCount),
                               std::numeric_limits<float>::infinity());
    std::vector<int> cameFrom(static_cast<std::size_t>(cellCount), -1);
    std::vector<bool> visited(static_cast<std::size_t>(cellCount), false);

    gScore[static_cast<std::size_t>(startIndex)] = 0.f;

    using QueueEntry = std::pair<float, int>;  // (f = g + h, indice de celda)
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> openSet;
    openSet.push({heuristic(start, goal), startIndex});

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    bool found = false;
    while (!openSet.empty()) {
        const int currentIndex = openSet.top().second;
        openSet.pop();

        if (visited[static_cast<std::size_t>(currentIndex)]) continue;
        visited[static_cast<std::size_t>(currentIndex)] = true;

        if (currentIndex == goalIndex) {
            found = true;
            break;
        }

        const int cx = currentIndex % width;
        const int cy = currentIndex / width;

        for (int i = 0; i < 4; ++i) {
            const int nx = cx + dx[i];
            const int ny = cy + dy[i];
            if (map.isWallAt(nx, ny)) continue;  // isWallAt ya valida los bordes del mapa

            const int neighborIndex = ny * width + nx;
            if (visited[static_cast<std::size_t>(neighborIndex)]) continue;

            const float tentativeG =
                gScore[static_cast<std::size_t>(currentIndex)] + TileMap::kTileSize;

            if (tentativeG < gScore[static_cast<std::size_t>(neighborIndex)]) {
                gScore[static_cast<std::size_t>(neighborIndex)] = tentativeG;
                cameFrom[static_cast<std::size_t>(neighborIndex)] = currentIndex;
                const float f = tentativeG + heuristic({nx, ny}, goal);
                openSet.push({f, neighborIndex});
            }
        }
    }

    if (!found) return std::nullopt;

    // Reconstruimos el camino recorriendo cameFrom hacia atras, desde
    // el objetivo hasta el origen, y luego invertimos el orden.
    std::vector<sf::Vector2f> path;
    for (int index = goalIndex; index != startIndex; index = cameFrom[static_cast<std::size_t>(index)]) {
        const int x = index % width;
        const int y = index / width;
        const sf::Vector2f cellCenter{(static_cast<float>(x) + 0.5f) * TileMap::kTileSize,
                                       (static_cast<float>(y) + 0.5f) * TileMap::kTileSize};
        path.push_back(cellCenter);
    }
    std::reverse(path.begin(), path.end());

    return path;
}

}  // namespace ecos