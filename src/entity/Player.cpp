#include "ecos/entity/Player.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <cmath>

#include "ecos/world/TileMap.hpp"

#include "ecos/render/SceneRenderer.hpp"

namespace ecos {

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

    const bool running = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                         sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
    setMovementInput(direction, running ? MovementMode::Running : MovementMode::Walking);
}

void Player::setMovementInput(sf::Vector2f direction, MovementMode mode) {
    const float length = direction.length();
    m_inputDirection = length > 1.f ? direction / length : direction;
    m_movementMode = mode;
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
    const sf::Vector2f previousPosition = m_position;
    const float speed = m_movementMode == MovementMode::Running ? kRunSpeed : kWalkSpeed;
    const sf::Vector2f velocity = m_inputDirection * speed * fixedDeltaTime;

    resolveAxis(m_position, velocity.x, /*isXAxis=*/true, map);
    resolveAxis(m_position, velocity.y, /*isXAxis=*/false, map);

    // La orientacion y la zancada siguen el desplazamiento que permite la colision.
    const auto displacement = m_position - previousPosition;
    if (displacement != sf::Vector2f{}) m_facing = displacement;
    m_stepCycle.advance(displacement.length(), m_movementMode);
}

void Player::render(const SceneRenderer& renderer) const {
    renderer.drawPlayer(m_position, m_facing, m_stepCycle.pose());
}

}  // namespace ecos
