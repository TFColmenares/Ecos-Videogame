#include "ecos/enemy/Enemy.hpp"

#include <cmath>
#include <iostream>

#include "ecos/enemy/ChaseState.hpp"
#include "ecos/enemy/PatrolState.hpp"

namespace ecos {

namespace {
float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const sf::Vector2f d = a - b;
    return std::sqrt(d.x * d.x + d.y * d.y);
}
}  // namespace

Enemy::Enemy(std::vector<sf::Vector2f> patrolPoints)
    : m_position(patrolPoints.empty() ? sf::Vector2f{0.f, 0.f} : patrolPoints.front()),
      m_patrolPoints(std::move(patrolPoints)),
      m_state(std::make_unique<PatrolState>()) {
    m_shape.setRadius(18.f);
    m_shape.setPointCount(3);  // triangulo: distinto al cuadrado del jugador
    m_shape.setOrigin({18.f, 18.f});
}

void Enemy::update(float fixedDeltaTime, sf::Vector2f playerPosition) {
    // El enemigo "atrapa" al jugador a corta distancia incluso sin
    // sonido de por medio (representa el contacto directo en la
    // oscuridad), salvo que ya lo este persiguiendo.
    if (!m_state->isChasing() &&
        distanceBetween(m_position, playerPosition) <= kCatchRadius) {
        transitionTo(std::make_unique<ChaseState>());
    }

    if (auto next = m_state->update(*this, fixedDeltaTime, playerPosition)) {
        transitionTo(std::move(next));
    }
}

void Enemy::render(sf::RenderWindow& window) const {
    m_shape.setPosition(m_position);
    m_shape.setFillColor(m_state->debugColor());
    window.draw(m_shape);
}

void Enemy::onSound(const SoundEvent& event, float perceivedIntensity) {
    if (perceivedIntensity < kHearingThreshold) return;

    if (auto next = m_state->onSound(*this, event, perceivedIntensity)) {
        transitionTo(std::move(next));
    }
}

void Enemy::transitionTo(std::unique_ptr<EnemyState> nextState) {
    std::cout << "[Enemy] " << m_state->name() << " -> " << nextState->name() << '\n';
    m_state = std::move(nextState);
    m_state->enter(*this);
}

bool Enemy::moveToward(sf::Vector2f target, float speed, float fixedDeltaTime) {
    const sf::Vector2f offset = target - m_position;
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);

    if (distance <= kArriveEpsilon) {
        return true;  // ya llego
    }

    const sf::Vector2f direction = offset / distance;
    const float step = speed * fixedDeltaTime;

    if (step >= distance) {
        m_position = target;
        return true;
    }

    m_position += direction * step;
    return false;
}

sf::Vector2f Enemy::patrolPoint(std::size_t index) const {
    if (m_patrolPoints.empty()) return m_position;
    return m_patrolPoints[index % m_patrolPoints.size()];
}

}  // namespace ecos