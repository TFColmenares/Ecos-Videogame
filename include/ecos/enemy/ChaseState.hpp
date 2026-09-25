#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class ChaseState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    bool isChasing() const override { return true; }
    sf::Color debugColor() const override { return sf::Color(220, 60, 60); }
    const char* name() const override { return "CHASING"; }
};

}  // namespace ecos