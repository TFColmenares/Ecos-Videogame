#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

// El enemigo persigue directamente al jugador. Si se aleja demasiado,
// el enemigo lo pierde y pasa a buscar cerca del ultimo punto visto.
class ChaseState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition) override;
    bool isChasing() const override { return true; }
    sf::Color debugColor() const override { return sf::Color(220, 60, 60); }
    const char* name() const override { return "CHASING"; }
};

}  // namespace ecos