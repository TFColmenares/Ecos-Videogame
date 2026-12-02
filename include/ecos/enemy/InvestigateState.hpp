#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class InvestigateState : public EnemyState {
public:
    explicit InvestigateState(sf::Vector2f target, bool followingTrap = false)
        : m_target(target), m_followingTrap(followingTrap) {}

    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    bool isFollowingTrap() const override { return m_followingTrap; }
    sf::Color debugColor() const override {
        return m_followingTrap ? sf::Color(200, 116, 241) : sf::Color(230, 200, 60);
    }
    const char* name() const override { return "INVESTIGATING"; }

private:
    sf::Vector2f m_target;
    bool m_followingTrap;
};

}  // namespace ecos