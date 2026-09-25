#pragma once

#include <SFML/Graphics.hpp>

namespace ecos {

class Player {
public:
    Player();

    // Lee el teclado y guarda la direccion deseada para este frame logico.
    void handleInput();

    // Aplica el movimiento y resuelve colisiones contra worldBounds
    // (por ahora, un unico rectangulo que representa los limites del mapa
    // de prueba; en la Etapa 7 esto se reemplaza por colisiones reales
    // contra las paredes del TileMap).
    void update(float fixedDeltaTime, const sf::FloatRect& worldBounds);

    void render(sf::RenderWindow& window) const;

    sf::Vector2f position() const { return m_position; }

    // True si el jugador esta pidiendo moverse este frame (usado por Game
    // para decidir si toca emitir un sonido de pasos).
    bool isMoving() const {
        return m_inputDirection.x != 0.f || m_inputDirection.y != 0.f;
    }

private:
    void resolveAxis(sf::Vector2f& position, float delta, bool isXAxis,
                      const sf::FloatRect& worldBounds) const;

    sf::Vector2f m_position{640.f, 360.f};
    sf::Vector2f m_inputDirection{0.f, 0.f};

    mutable sf::RectangleShape m_shape;

    static constexpr float kSpeed = 220.f;
    static constexpr float kHalfSize = 16.f;
};

}  // namespace ecos