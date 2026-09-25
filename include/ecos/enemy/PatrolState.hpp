#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class PatrolState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    const char* name() const override { return "PATROLLING"; }
};

}  // namespace ecos