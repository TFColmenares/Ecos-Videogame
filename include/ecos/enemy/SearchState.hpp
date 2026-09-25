#pragma once

#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

// El enemigo vigila brevemente la ultima zona conocida antes de
// rendirse y volver a su ruta de patrulla.
class SearchState : public EnemyState {
public:
    explicit SearchState(sf::Vector2f lastKnownPosition)
        : m_lastKnownPosition(lastKnownPosition) {}

    void enter(Enemy& enemy) override;
    std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                        sf::Vector2f playerPosition) override;
    std::unique_ptr<EnemyState> onSound(Enemy& enemy, const SoundEvent& event,
                                         float perceivedIntensity) override;
    sf::Color debugColor() const override { return sf::Color(230, 140, 60); }
    const char* name() const override { return "SEARCHING"; }

private:
    sf::Vector2f m_lastKnownPosition;
    float m_timeRemaining = 0.f;
};

}  // namespace ecos