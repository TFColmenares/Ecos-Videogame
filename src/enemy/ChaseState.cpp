#include "ecos/enemy/ChaseState.hpp"

#include <cmath>

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/SearchState.hpp"

namespace ecos {

std::unique_ptr<EnemyState> ChaseState::update(Enemy& enemy, float fixedDeltaTime,
                                                 sf::Vector2f playerPosition,
                                                 const TileMap& map) {
    enemy.moveToward(playerPosition, enemy.behavior().chaseSpeed, fixedDeltaTime, map);

    const sf::Vector2f offset = playerPosition - enemy.position();
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);

    if (distance > enemy.behavior().loseChaseDistance) {
        return std::make_unique<SearchState>(playerPosition);
    }
    return nullptr;
}

}  // namespace ecos