#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class InvestigateState : public EnemyState {
public:
    explicit InvestigateState(sf::Vector2f target) : m_target(target) {}

    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    sf::Color debugColor() const override { return sf::Color(230, 200, 60); }
    const char* name() const override { return "INVESTIGATING"; }

private:
    sf::Vector2f m_target;
};

}  // namespace ecos