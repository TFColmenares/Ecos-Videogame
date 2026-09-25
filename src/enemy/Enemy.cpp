#include "ecos/enemy/Enemy.hpp"

#include <cmath>
#include <iostream>

#include "ecos/enemy/ChaseState.hpp"
#include "ecos/enemy/PatrolState.hpp"
#include "ecos/world/TileMap.hpp"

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
    m_shape.setRadius(kHalfSize);
    m_shape.setPointCount(3);
    m_shape.setOrigin({kHalfSize, kHalfSize});
}

void Enemy::update(float fixedDeltaTime, sf::Vector2f playerPosition, const TileMap& map) {
    if (!m_state->isChasing() &&
        distanceBetween(m_position, playerPosition) <= kCatchRadius) {
        transitionTo(std::make_unique<ChaseState>());
    }

    if (auto next = m_state->update(*this, fixedDeltaTime, playerPosition, map)) {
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

bool Enemy::moveToward(sf::Vector2f target, float speed, float fixedDeltaTime,
                        const TileMap& map) {
    const sf::Vector2f offset = target - m_position;
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);

    if (distance <= kArriveEpsilon) {
        return true;
    }

    const sf::Vector2f direction = offset / distance;
    const float step = speed * fixedDeltaTime;
    const sf::Vector2f candidate = (step >= distance) ? target : m_position + direction * step;

    const sf::FloatRect candidateBounds(
        {candidate.x - kHalfSize, candidate.y - kHalfSize},
        {kHalfSize * 2.f, kHalfSize * 2.f});

    if (map.isRectBlocked(candidateBounds)) {
        // Sin pathfinding todavia: si el camino directo esta bloqueado
        // por una pared, el enemigo se detiene en vez de atravesarla.
        // Se resuelve con A* en la siguiente mejora.
        return false;
    }

    m_position = candidate;
    return (step >= distance);
}

sf::Vector2f Enemy::patrolPoint(std::size_t index) const {
    if (m_patrolPoints.empty()) return m_position;
    return m_patrolPoints[index % m_patrolPoints.size()];
}

}  // namespace ecos