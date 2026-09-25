#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

// El enemigo regresa caminando hasta su punto de patrulla actual,
// y retoma la patrulla normal desde ahi.
class ReturnState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition) override;
    sf::Color debugColor() const override { return sf::Color(90, 130, 220); }
    const char* name() const override { return "RETURNING"; }
};

}  // namespace ecos