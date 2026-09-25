#include "ecos/enemy/InvestigateState.hpp"

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/SearchState.hpp"

namespace ecos {

std::unique_ptr<EnemyState> InvestigateState::update(Enemy& enemy, float fixedDeltaTime,
                                                       sf::Vector2f /*playerPosition*/) {
    const bool arrived = enemy.moveToward(m_target, Enemy::kInvestigateSpeed, fixedDeltaTime);

    if (arrived) {
        return std::make_unique<SearchState>(m_target);
    }

    return nullptr;
}

std::unique_ptr<EnemyState> InvestigateState::onSound(Enemy& /*enemy*/,
                                                        const SoundEvent& event,
                                                        float /*perceivedIntensity*/) {
    // Un nuevo sonido, mientras ya vamos a investigar otro, redirige
    // el objetivo: el enemigo sigue la pista mas reciente.
    m_target = event.position;
    return nullptr;
}

}  // namespace ecos