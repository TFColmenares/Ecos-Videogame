#include "ecos/enemy/PatrolState.hpp"

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/InvestigateState.hpp"

namespace ecos {

std::unique_ptr<EnemyState> PatrolState::update(Enemy& enemy, float fixedDeltaTime,
                                                 sf::Vector2f /*playerPosition*/,
                                                 const TileMap& map) {
    if (enemy.patrolPointCount() == 0) return nullptr;

    const sf::Vector2f target = enemy.patrolPoint(enemy.patrolIndex());
    const bool arrived = enemy.moveToward(target, enemy.behavior().patrolSpeed, fixedDeltaTime, map);

    if (arrived) {
        enemy.setPatrolIndex((enemy.patrolIndex() + 1) % enemy.patrolPointCount());
    }
    return nullptr;
}

std::unique_ptr<EnemyState> PatrolState::onSound(Enemy& /*enemy*/, const SoundEvent& event,
                                                  float /*perceivedIntensity*/) {
    return std::make_unique<InvestigateState>(event.position);
}

}  // namespace ecos