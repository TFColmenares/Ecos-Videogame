#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace ecos {

enum class TileType { Floor, Wall };

// Representa el nivel como una cuadricula de celdas cuadradas, cargada
// desde texto plano ('#' pared, '.' piso). Toda colision (jugador,
// enemigo) y la propagacion de sonido consultan esta cuadricula, en vez
// del rectangulo de prueba usado en etapas anteriores.
class TileMap {
public:
    bool loadFromFile(const std::string& path);
    bool loadFromString(const std::string& text);

    int width() const { return m_width; }
    int height() const { return m_height; }
    static constexpr float kTileSize = 64.f;

    sf::Vector2i worldToTile(sf::Vector2f worldPosition) const;
    bool isWallAt(int tileX, int tileY) const;

    // True si algun punto del rectangulo (coordenadas de mundo) cae
    // sobre una celda solida. Base de la colision AABB del jugador y
    // el enemigo.
    bool isRectBlocked(const sf::FloatRect& rect) const;

    // "Distancia sonora" entre dos puntos: como una linea recta, pero
    // encareciendo el paso por celdas solidas (kWallSoundPenalty), para
    // representar que el sonido se atenua al cruzar paredes. Se calcula
    // con Dijkstra sobre la cuadricula -una variante de BFS con pesos,
    // necesaria porque cruzar pared no cuesta lo mismo que cruzar aire.
    float soundDistance(sf::Vector2f from, sf::Vector2f to) const;

    void render(sf::RenderWindow& window) const;

    static constexpr float kWallSoundPenalty = 3.f;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<TileType> m_tiles;
};

}  // namespace ecos