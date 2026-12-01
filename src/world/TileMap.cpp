#include "ecos/world/TileMap.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>

#include "ecos/render/SceneRenderer.hpp"

namespace ecos {

bool TileMap::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return loadFromString(buffer.str());
}

bool TileMap::loadFromString(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || std::all_of(line.begin(), line.end(), [](unsigned char ch) {
                return std::isspace(ch);
            })) {
            continue;
        }
        lines.push_back(line);
    }
    if (lines.empty()) return false;

    const std::size_t width = lines.front().size();
    for (const auto& l : lines) {
        if (l.size() != width) return false;
    }

    m_width = static_cast<int>(width);
    m_height = static_cast<int>(lines.size());
    const std::size_t cellCount =
        static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height);

    m_tiles.assign(cellCount, TileType::Floor);
    m_doorIds.assign(cellCount, 0);
    m_doorOpen.clear();
    m_exitTiles.clear();
    ++m_navigationRevision;

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const unsigned char c =
                static_cast<unsigned char>(lines[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]);
            const std::size_t index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) +
                static_cast<std::size_t>(x);

            if (c == '#') {
                m_tiles[index] = TileType::Wall;
            } else if (c == 'X') {
                m_tiles[index] = TileType::Floor;
                m_exitTiles.push_back({x, y});
            } else if (c == '.' || std::isspace(c)) {
                m_tiles[index] = TileType::Floor;
            } else {
                // Cualquier otro caracter distinto de espacios y vacios se
                // interpreta como el id de una puerta. Empieza cerrada por defecto.
                m_tiles[index] = TileType::Door;
                m_doorIds[index] = static_cast<char>(c);
                if (m_doorOpen.find(static_cast<char>(c)) == m_doorOpen.end()) {
                    m_doorOpen[static_cast<char>(c)] = false;
                }
            }
        }
    }
    return true;
}

TileType TileMap::tileTypeAt(int x, int y) const {
    if (x < 0 || x >= m_width || y < 0 || y >= m_height) return TileType::Wall;
    return m_tiles[static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) +
                    static_cast<std::size_t>(x)];
}

sf::Vector2i TileMap::worldToTile(sf::Vector2f worldPosition) const {
    return sf::Vector2i(static_cast<int>(std::floor(worldPosition.x / kTileSize)),
                         static_cast<int>(std::floor(worldPosition.y / kTileSize)));
}

bool TileMap::isWallAt(int tileX, int tileY) const {
    const TileType type = tileTypeAt(tileX, tileY);
    if (type == TileType::Wall) return true;
    if (type == TileType::Door) {
        const std::size_t index =
            static_cast<std::size_t>(tileY) * static_cast<std::size_t>(m_width) +
            static_cast<std::size_t>(tileX);
        return !isDoorOpen(m_doorIds[index]);
    }
    return false;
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

    using QueueEntry = std::pair<float, int>;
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

bool TileMap::isDoorOpen(char id) const {
    const auto it = m_doorOpen.find(id);
    return it != m_doorOpen.end() && it->second;
}

void TileMap::setDoorOpen(char id, bool open) {
    const auto door = m_doorOpen.find(id);
    if (door == m_doorOpen.end() || door->second == open) return;
    door->second = open;
    ++m_navigationRevision;
}

bool TileMap::isExitAt(sf::Vector2f worldPosition) const {
    const sf::Vector2i tile = worldToTile(worldPosition);
    return std::find(m_exitTiles.begin(), m_exitTiles.end(), tile) != m_exitTiles.end();
}

void TileMap::render(const SceneRenderer& renderer) const {
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const sf::Vector2f center{(x + 0.5f) * kTileSize, (y + 0.5f) * kTileSize};
            renderer.drawFloor(center, (x + y) % 2 == 0);

            const TileType type = tileTypeAt(x, y);
            if (type == TileType::Wall) {
                renderer.drawWall(center);
            } else if (type == TileType::Door) {
                renderer.drawDoor(center, !isWallAt(x, y));
            } else if (isExitAt(center)) {
                renderer.drawExit(center);
            }
        }
    }
}

}  // namespace ecos
