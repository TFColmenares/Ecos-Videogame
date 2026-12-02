#include "ecos/enemy/Enemy.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "ecos/enemy/ChaseState.hpp"
#include "ecos/enemy/InvestigateState.hpp"
#include "ecos/enemy/PatrolState.hpp"
#include "ecos/enemy/Pathfinder.hpp"
#include "ecos/world/TileMap.hpp"

#include "ecos/render/SceneRenderer.hpp"

namespace ecos {

namespace {
float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const sf::Vector2f d = a - b;
    return std::sqrt(d.x * d.x + d.y * d.y);
}
}  // namespace

Enemy::Enemy(std::vector<sf::Vector2f> patrolPoints, EnemyBehavior behavior)
    : m_position(patrolPoints.empty() ? sf::Vector2f{0.f, 0.f} : patrolPoints.front()),
      m_patrolPoints(std::move(patrolPoints)),
      m_behavior(behavior),
      m_state(std::make_unique<PatrolState>()) {}

void Enemy::update(float fixedDeltaTime, sf::Vector2f playerPosition, const TileMap& map) {
    if (!m_state->isChasing() && !m_state->isFollowingTrap() &&
        distanceBetween(m_position, playerPosition) <= m_behavior.catchRadius) {
        transitionTo(std::make_unique<ChaseState>());
    }

    const auto previous = m_position;
    const auto mode = movementMode();
    if (auto next = m_state->update(*this, fixedDeltaTime, playerPosition, map)) {
        transitionTo(std::move(next));
    }
    m_stepCycle.advance((m_position - previous).length(), mode);
}

void Enemy::render(const SceneRenderer& renderer, float echoVisibility) const {
    if (echoVisibility > 0.f) {
        renderer.drawCreature(m_position, m_facing, m_state->debugColor(), echoVisibility, m_stepCycle.pose());
    }
}

void Enemy::onSound(const SoundEvent& event, float perceivedIntensity) {
    if (event.type == SoundType::Trap) {
        transitionTo(std::make_unique<InvestigateState>(event.position, /*followingTrap=*/true));
        return;
    }
    if (m_state->isFollowingTrap() || perceivedIntensity < m_behavior.hearingThreshold) return;

    if (auto next = m_state->onSound(*this, event, perceivedIntensity)) {
        transitionTo(std::move(next));
    }
}

void Enemy::transitionTo(std::unique_ptr<EnemyState> nextState) {
    std::cout << "[Enemy] " << m_state->name() << " -> " << nextState->name() << '\n';
    m_state = std::move(nextState);
    m_state->enter(*this);

    // El nuevo estado casi siempre implica un nuevo objetivo de
    // movimiento: invalidamos la ruta para forzar un recalculo.
    m_pathComputed = false;
}

void Enemy::ensurePath(sf::Vector2f target, const TileMap& map) {
    const bool targetMoved = distanceBetween(target, m_pathTarget) > kRepathThreshold ||
                             map.worldToTile(target) != map.worldToTile(m_pathTarget);
    if (m_pathComputed && !targetMoved && m_pathMap == &map &&
        m_pathMapRevision == map.navigationRevision()) {
        return;
    }

    m_pathTarget = target;
    m_pathMap = &map;
    m_pathMapRevision = map.navigationRevision();
    m_pathComputed = true;
    m_pathIndex = 0;
    m_path.clear();

    auto path = Pathfinder::findPath(map, m_position, target);
    m_targetReachable = path.has_value();
    if (!path) return;

    m_path = std::move(*path);
    if (!m_path.empty()) {
        // Centrar al enemigo antes de cruzar a la siguiente celda.
        const sf::Vector2i start = map.worldToTile(m_position);
        const sf::Vector2f center{(start.x + 0.5f) * TileMap::kTileSize,
                                  (start.y + 0.5f) * TileMap::kTileSize};
        m_path.insert(m_path.begin(), center);
    }
}

bool Enemy::moveToward(sf::Vector2f target, float speed, float fixedDeltaTime,
                       const TileMap& map) {
    ensurePath(target, map);
    if (!m_targetReachable) return false;

    // Una ruta vacia tambien es valida si el objetivo esta en la misma celda.
    while (m_pathIndex < m_path.size() && m_position == m_path[m_pathIndex]) {
        ++m_pathIndex;
    }
    const bool finalSegment = m_pathIndex == m_path.size();
    const sf::Vector2f waypoint = finalSegment ? target : m_path[m_pathIndex];
    const sf::Vector2f offset = waypoint - m_position;
    const float distance = distanceBetween(m_position, waypoint);
    if (finalSegment && distance <= kArriveEpsilon) return true;

    const float step = std::min(speed * fixedDeltaTime, distance);
    const sf::Vector2f next = step == distance ? waypoint : m_position + offset * (step / distance);
    const sf::Vector2f halfSize{kHalfSize, kHalfSize};
    if (map.isRectBlocked({next - halfSize, halfSize * 2.f})) return false;

    if (next != m_position) {
        m_facing = next - m_position;
        m_position = next;
    }
    return finalSegment && distance - step <= kArriveEpsilon;
}

sf::Vector2f Enemy::patrolPoint(std::size_t index) const {
    if (m_patrolPoints.empty()) return m_position;
    return m_patrolPoints[index % m_patrolPoints.size()];
}

}  // namespace ecos
