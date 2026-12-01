#include "ecos/world/ArchiveLevel.hpp"

#include <stdexcept>
#include <string>

namespace ecos::archive {

TileMap loadMap() {
    const std::string path = std::string(ECOS_ASSETS_DIR) + "/maps/archivo_subterraneo.txt";
    TileMap map;
    if (!map.loadFromFile(path)) {
        throw std::runtime_error("No se pudo cargar el mapa: " + path);
    }
    return map;
}

std::vector<sf::Vector2f> patrolPoints() {
    return {tileCenter({25, 15}), tileCenter({27, 10}), tileCenter({16, 10}),
            tileCenter({7, 11}), tileCenter({5, 17}), tileCenter({17, 17})};
}

}  // namespace ecos::archive
