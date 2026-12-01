#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>

namespace ecos {

class TileMap;

// Calcula la ruta mas corta entre dos puntos del mundo, evitando paredes,
// usando A* sobre la cuadricula del TileMap. Es una extension con
// heuristica del Dijkstra que ya usa TileMap::soundDistance: mismo
// esqueleto (cola de prioridad + distancias acumuladas), pero guiado
// hacia el objetivo en vez de explorar el mapa entero.
class Pathfinder {
public:
    // Devuelve una lista de puntos (centros de celda, en coordenadas de
    // mundo) desde el primer paso despues de "from" hasta "to", o
    // std::nullopt si no existe camino (por ejemplo, el objetivo esta
    // encerrado por paredes).
    static std::optional<std::vector<sf::Vector2f>> findPath(const TileMap& map,
                                                               sf::Vector2f from,
                                                               sf::Vector2f to);
};

}  // namespace ecos