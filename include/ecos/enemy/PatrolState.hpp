#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

// El enemigo camina de un punto de patrulla al siguiente, en bucle.
// Si escucha un sonido suficientemente fuerte, va a investigarlo.
class PatrolState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    const char* name() const override { return "PATROLLING"; }
};

}  // namespace ecos