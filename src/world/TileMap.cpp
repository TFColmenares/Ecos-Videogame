#include "ecos/world/TileMap.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>

namespace ecos {

bool TileMap::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return loadFromString(buffer.str());
}

bool TileMap::loadFromString(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();  // Windows: quita el retorno de carro sobrante.
        }
        if (line.empty()) continue;
        lines.push_back(line);
    }

    if (lines.empty()) return false;

    const std::size_t width = lines.front().size();
    for (const auto& l : lines) {
        if (l.size() != width) return false;  // todas las filas deben medir igual
    }

    m_width = static_cast<int>(width);
    m_height = static_cast<int>(lines.size());
    m_tiles.assign(static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height),
                   TileType::Floor);

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const char c = lines[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
            m_tiles[static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) +
                     static_cast<std::size_t>(x)] =
                (c == '#') ? TileType::Wall : TileType::Floor;
        }
    }
    return true;
}

sf::Vector2i TileMap::worldToTile(sf::Vector2f worldPosition) const {
    return sf::Vector2i(static_cast<int>(std::floor(worldPosition.x / kTileSize)),
                         static_cast<int>(std::floor(worldPosition.y / kTileSize)));
}

bool TileMap::isWallAt(int tileX, int tileY) const {
    if (tileX < 0 || tileX >= m_width || tileY < 0 || tileY >= m_height) {
        return true;  // fuera del mapa se trata como solido
    }
    return m_tiles[static_cast<std::size_t>(tileY) * static_cast<std::size_t>(m_width) +
                    static_cast<std::size_t>(tileX)] == TileType::Wall;
}

bool TileMap::isRectBlocked(const sf::FloatRect& rect) const {
    const int minX = static_cast<int>(std::floor(rect.position.x / kTileSize));
    const int maxX = static_cast<int>(std::floor((rect.position.x + rect.size.x - 0.01f) / kTileSize));
    const int minY = static_cast<int>(std::floor(rect.position.y / kTileSize));
    const int maxY = static_cast<int>(std::floor((rect.position.y + rect.size.y - 0.01f) / kTileSize));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            if (isWallAt(x, y)) return true;
        }
    }
    return false;
}

float TileMap::soundDistance(sf::Vector2f from, sf::Vector2f to) const {
    const sf::Vector2i start = worldToTile(from);
    const sf::Vector2i goal = worldToTile(to);

    if (start.x < 0 || start.x >= m_width || start.y < 0 || start.y >= m_height ||
        goal.x < 0 || goal.x >= m_width || goal.y < 0 || goal.y >= m_height) {
        const sf::Vector2f offset = to - from;
        return std::sqrt(offset.x * offset.x + offset.y * offset.y);
    }

    const int cellCount = m_width * m_height;
    std::vector<float> dist(static_cast<std::size_t>(cellCount),
                             std::numeric_limits<float>::infinity());

    const int startIndex = start.y * m_width + start.x;
    const int goalIndex = goal.y * m_width + goal.x;
    dist[static_cast<std::size_t>(startIndex)] = 0.f;

    using QueueEntry = std::pair<float, int>;  // (distancia acumulada, indice de celda)
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> queue;
    queue.push({0.f, startIndex});

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    while (!queue.empty()) {
        const auto [currentDist, currentIndex] = queue.top();
        queue.pop();

        if (currentIndex == goalIndex) break;
        if (currentDist > dist[static_cast<std::size_t>(currentIndex)]) continue;

        const int cx = currentIndex % m_width;
        const int cy = currentIndex / m_width;

        for (int i = 0; i < 4; ++i) {
            const int nx = cx + dx[i];
            const int ny = cy + dy[i];
            if (nx < 0 || nx >= m_width || ny < 0 || ny >= m_height) continue;

            const int neighborIndex = ny * m_width + nx;
            const float edgeCost = kTileSize * (isWallAt(nx, ny) ? kWallSoundPenalty : 1.f);
            const float newDist = currentDist + edgeCost;

            if (newDist < dist[static_cast<std::size_t>(neighborIndex)]) {
                dist[static_cast<std::size_t>(neighborIndex)] = newDist;
                queue.push({newDist, neighborIndex});
            }
        }
    }

    return dist[static_cast<std::size_t>(goalIndex)];
}

void TileMap::render(sf::RenderWindow& window) const {
    sf::RectangleShape tileShape({kTileSize, kTileSize});
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const bool wall = isWallAt(x, y);
            tileShape.setPosition({static_cast<float>(x) * kTileSize,
                                    static_cast<float>(y) * kTileSize});
            tileShape.setFillColor(wall ? sf::Color(70, 60, 65) : sf::Color(35, 33, 40));
            window.draw(tileShape);
        }
    }
}

}  // namespace ecos