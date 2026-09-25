#include "ecos/entity/Player.hpp"

#include <cmath>

namespace ecos {

Player::Player() {
    m_shape.setSize({kHalfSize * 2.f, kHalfSize * 2.f});
    m_shape.setOrigin({kHalfSize, kHalfSize});
    m_shape.setFillColor(sf::Color(80, 180, 220));
}

void Player::handleInput() {
    sf::Vector2f direction{0.f, 0.f};

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
        direction.y -= 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
        direction.y += 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
        direction.x -= 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
        direction.x += 1.f;
    }

    // Normalizamos para que moverse en diagonal no sea mas rapido
    // que moverse en linea recta (la suma de dos ejes unitarios mide
    // sqrt(2), no 1).
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 0.f) {
        direction /= length;
    }

    m_inputDirection = direction;
}

void Player::resolveAxis(sf::Vector2f& position, float delta, bool isXAxis,
                          const sf::FloatRect& worldBounds) const {
    if (isXAxis) {
        position.x += delta;
    } else {
        position.y += delta;
    }

    // Choque simple contra los bordes del rectangulo del mundo.
    // Cuando exista un TileMap real, esta funcion se cambia para
    // consultar las celdas solidas en vez de un unico rectangulo.
    const float minX = worldBounds.position.x + kHalfSize;
    const float maxX = worldBounds.position.x + worldBounds.size.x - kHalfSize;
    const float minY = worldBounds.position.y + kHalfSize;
    const float maxY = worldBounds.position.y + worldBounds.size.y - kHalfSize;

    if (position.x < minX) position.x = minX;
    if (position.x > maxX) position.x = maxX;
    if (position.y < minY) position.y = minY;
    if (position.y > maxY) position.y = maxY;
}

void Player::update(float fixedDeltaTime, const sf::FloatRect& worldBounds) {
    const sf::Vector2f velocity = m_inputDirection * kSpeed * fixedDeltaTime;

    // Ejes separados: primero X, luego Y. Asi, si chocas en diagonal
    // contra una esquina, sigues deslizando por el eje libre en vez
    // de quedar completamente bloqueado.
    resolveAxis(m_position, velocity.x, /*isXAxis=*/true, worldBounds);
    resolveAxis(m_position, velocity.y, /*isXAxis=*/false, worldBounds);
}

void Player::render(sf::RenderWindow& window) const {
    m_shape.setPosition(m_position);
    window.draw(m_shape);
}

}  // namespace ecos