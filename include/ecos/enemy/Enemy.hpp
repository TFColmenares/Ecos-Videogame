#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

#include "ecos/audio/ISoundListener.hpp"
#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

// Enemigo cuya IA se basa en el sonido, no en la vision. Escucha al
// SoundSystem (ISoundListener) y reacciona segun su estado actual
// (patron State). Todavia sin pathfinding: se mueve en linea recta
// hacia su objetivo, porque el TileMap real (con paredes que rodear)
// llega en la Etapa 7.
class Enemy : public ISoundListener {
public:
    explicit Enemy(std::vector<sf::Vector2f> patrolPoints);

    void update(float fixedDeltaTime, sf::Vector2f playerPosition);
    void render(sf::RenderWindow& window) const;

    // ISoundListener
    sf::Vector2f soundListenerPosition() const override { return m_position; }
    void onSound(const SoundEvent& event, float perceivedIntensity) override;

    sf::Vector2f position() const { return m_position; }
    const char* currentStateName() const { return m_state->name(); }

    // --- Usado por los estados concretos (no por Game) ---
    void transitionTo(std::unique_ptr<EnemyState> nextState);
    bool moveToward(sf::Vector2f target, float speed, float fixedDeltaTime);

    sf::Vector2f patrolPoint(std::size_t index) const;
    std::size_t patrolPointCount() const { return m_patrolPoints.size(); }
    void setPatrolIndex(std::size_t index) { m_patrolIndex = index; }
    std::size_t patrolIndex() const { return m_patrolIndex; }

    static constexpr float kPatrolSpeed = 70.f;
    static constexpr float kInvestigateSpeed = 110.f;
    static constexpr float kChaseSpeed = 160.f;
    static constexpr float kReturnSpeed = 90.f;
    static constexpr float kArriveEpsilon = 6.f;
    static constexpr float kHearingThreshold = 8.f;
    static constexpr float kCatchRadius = 40.f;
    static constexpr float kLoseChaseDistance = 260.f;
    static constexpr float kSearchDuration = 4.f;

private:
    sf::Vector2f m_position;
    std::vector<sf::Vector2f> m_patrolPoints;
    std::size_t m_patrolIndex = 0;

    std::unique_ptr<EnemyState> m_state;

    mutable sf::CircleShape m_shape;
};

}  // namespace ecos