#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class SearchState : public EnemyState {
public:
    explicit SearchState(sf::Vector2f lastKnownPosition)
        : m_lastKnownPosition(lastKnownPosition) {}

    void enter(Enemy& enemy) override;
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition,
                                        const TileMap& map) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    sf::Color debugColor() const override { return sf::Color(230, 140, 60); }
    const char* name() const override { return "SEARCHING"; }

private:
    sf::Vector2f m_lastKnownPosition;
    sf::Vector2f m_exploreTarget;
    float m_searchAngle = 0.f;
    float m_turnDirection = 1.f;
    float m_timeRemaining = 0.f;
};

}  // namespace ecos