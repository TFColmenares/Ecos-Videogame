#include "ecos/entity/Player.hpp"

#include <cmath>

#include "ecos/world/TileMap.hpp"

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

    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 0.f) {
        direction /= length;
    }

    m_inputDirection = direction;
}

void Player::resolveAxis(sf::Vector2f& position, float delta, bool isXAxis,
                          const TileMap& map) const {
    sf::Vector2f candidate = position;
    if (isXAxis) {
        candidate.x += delta;
    } else {
        candidate.y += delta;
    }

    const sf::FloatRect candidateBounds(
        {candidate.x - kHalfSize, candidate.y - kHalfSize},
        {kHalfSize * 2.f, kHalfSize * 2.f});

    if (!map.isRectBlocked(candidateBounds)) {
        position = candidate;
    }
}

void Player::update(float fixedDeltaTime, const TileMap& map) {
    const sf::Vector2f velocity = m_inputDirection * kSpeed * fixedDeltaTime;

    resolveAxis(m_position, velocity.x, /*isXAxis=*/true, map);
    resolveAxis(m_position, velocity.y, /*isXAxis=*/false, map);
}

void Player::render(sf::RenderWindow& window) const {
    m_shape.setPosition(m_position);
    window.draw(m_shape);
}

}  // namespace ecos