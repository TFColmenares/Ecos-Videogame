#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace ecos {

class EchoPulse;
class SceneRenderer;

enum class TileType { Floor, Wall, Door };

class TileMap {
public:
    bool loadFromFile(const std::string& path);
    bool loadFromString(const std::string& text);

    int width() const { return m_width; }
    int height() const { return m_height; }
    std::size_t navigationRevision() const { return m_navigationRevision; }
    static constexpr float kTileSize = 64.f;

    sf::Vector2i worldToTile(sf::Vector2f worldPosition) const;

    // Una celda bloquea (jugador, enemigo, sonido) si es pared, o si es
    // una puerta que sigue cerrada. Pathfinder y SoundSystem::distance
    // consultan esta funcion sin saber nada de puertas: una puerta
    // cerrada simplemente "es pared" para ellos.
    bool isWallAt(int tileX, int tileY) const;
    bool isRectBlocked(const sf::FloatRect& rect) const;
    float soundDistance(sf::Vector2f from, sf::Vector2f to) const;

    // Puertas: identificadas por un caracter (su id en el mapa de texto).
    // Empiezan cerradas por defecto al cargarse.
    bool isDoorOpen(char id) const;
    void setDoorOpen(char id, bool open);
    void setInteriorWall(sf::Vector2i tile, bool wall);

    // Salidas: casillas transitables marcadas con 'X' en el mapa.
    bool isExitAt(sf::Vector2f worldPosition) const;

    void renderTerrain(const SceneRenderer& renderer) const;
    void renderEchoGeometry(const SceneRenderer& renderer, const std::vector<EchoPulse>& echoes,
                            sf::Vector2f viewer = {},
                            float viewRange = std::numeric_limits<float>::infinity()) const;

    static constexpr float kWallSoundPenalty = 3.f;

private:
    TileType tileTypeAt(int x, int y) const;

    std::size_t m_navigationRevision = 0;
    int m_width = 0;
    int m_height = 0;
    std::vector<TileType> m_tiles;
    std::vector<char> m_doorIds;               // 0 si la celda no es puerta
    std::unordered_map<char, bool> m_doorOpen;  // id de puerta -> abierta?
    std::vector<sf::Vector2i> m_exitTiles;
};

}  // namespace ecos
