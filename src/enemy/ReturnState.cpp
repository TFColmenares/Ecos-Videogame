#include "ecos/enemy/ReturnState.hpp"

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/PatrolState.hpp"

namespace ecos {

std::unique_ptr<EnemyState> ReturnState::update(Enemy& enemy, float fixedDeltaTime,
                                                  sf::Vector2f /*playerPosition*/,
                                                  const TileMap& map) {
    if (enemy.patrolPointCount() == 0) return std::make_unique<PatrolState>();

    const sf::Vector2f target = enemy.patrolPoint(enemy.patrolIndex());
    const bool arrived = enemy.moveToward(target, enemy.behavior().returnSpeed, fixedDeltaTime, map);

    if (arrived) {
        return std::make_unique<PatrolState>();
    }
    return nullptr;
}

}  // namespace ecos