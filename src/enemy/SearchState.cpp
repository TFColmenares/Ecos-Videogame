#include "ecos/enemy/SearchState.hpp"

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/InvestigateState.hpp"
#include "ecos/enemy/ReturnState.hpp"

namespace ecos {

void SearchState::enter(Enemy& /*enemy*/) {
    m_timeRemaining = Enemy::kSearchDuration;
}

std::unique_ptr<EnemyState> SearchState::update(Enemy& /*enemy*/, float fixedDeltaTime,
                                                 sf::Vector2f /*playerPosition*/,
                                                 const TileMap& /*map*/) {
    m_timeRemaining -= fixedDeltaTime;
    if (m_timeRemaining <= 0.f) {
        return std::make_unique<ReturnState>();
    }
    return nullptr;
}

std::unique_ptr<EnemyState> SearchState::onSound(Enemy& /*enemy*/, const SoundEvent& event,
                                                  float /*perceivedIntensity*/) {
    return std::make_unique<InvestigateState>(event.position);
}

}  // namespace ecos