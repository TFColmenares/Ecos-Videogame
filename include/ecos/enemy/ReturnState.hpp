#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class ReturnState : public EnemyState {
public:
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    sf::Color debugColor() const override { return sf::Color(90, 130, 220); }
    const char* name() const override { return "RETURNING"; }
};

}  // namespace ecos