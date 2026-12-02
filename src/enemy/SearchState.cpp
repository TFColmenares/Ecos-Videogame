#include "ecos/enemy/SearchState.hpp"

#include <cmath>

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/InvestigateState.hpp"
#include "ecos/enemy/ReturnState.hpp"

namespace ecos {
namespace {
float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const sf::Vector2f offset = a - b;
    return std::sqrt(offset.x * offset.x + offset.y * offset.y);
}

sf::Vector2f advanceAroundPoint(sf::Vector2f center, float angle, float radius) {
    return {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
}
}  // namespace

void SearchState::enter(Enemy& enemy) {
    m_timeRemaining = enemy.behavior().searchDuration;
    m_exploreTarget = m_lastKnownPosition;
    m_searchAngle = 0.f;
    m_turnDirection = 1.f;
}

std::unique_ptr<EnemyState> SearchState::update(Enemy& enemy, float fixedDeltaTime,
                                                 sf::Vector2f /*playerPosition*/,
                                                 const TileMap& map) {
    const sf::Vector2f previousPosition = enemy.position();

    if (distanceBetween(enemy.position(), m_exploreTarget) <= Enemy::kArriveEpsilon * 2.f) {
        m_searchAngle += m_turnDirection * 0.9f;
        if (std::abs(m_searchAngle) > 2.6f) {
            m_turnDirection *= -1.f;
            m_searchAngle = std::copysign(2.6f, m_searchAngle);
        }
        const float radius = (80.f + 50.f * std::sin(m_searchAngle * 0.7f)) *
                             enemy.behavior().searchRadiusScale;
        m_exploreTarget = advanceAroundPoint(m_lastKnownPosition, m_searchAngle, radius);
    }

    enemy.moveToward(m_exploreTarget, enemy.behavior().investigateSpeed, fixedDeltaTime, map);

    if (distanceBetween(enemy.position(), previousPosition) < 0.1f) {
        m_exploreTarget = advanceAroundPoint(m_lastKnownPosition, m_searchAngle + 1.2f,
                                            90.f * enemy.behavior().searchRadiusScale);
        m_searchAngle += 0.7f * m_turnDirection;
    }

    m_timeRemaining -= fixedDeltaTime;
    if (m_timeRemaining <= 0.f) {
        return std::make_unique<ReturnState>();
    }
    return nullptr;
}

std::unique_ptr<EnemyState> SearchState::onSound(Enemy& /*enemy*/, const SoundEvent& event,
                                                  float /*perceivedIntensity*/) {
    m_lastKnownPosition = event.position;
    m_exploreTarget = event.position;
    m_searchAngle = std::atan2(event.position.y - m_lastKnownPosition.y,
                               event.position.x - m_lastKnownPosition.x);
    return std::make_unique<InvestigateState>(event.position);
}

}  // namespace ecos