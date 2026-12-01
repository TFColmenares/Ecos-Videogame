#pragma once

#include <SFML/System/Vector2.hpp>
#include <memory>
#include <vector>

#include "ecos/audio/ISoundListener.hpp"
#include "ecos/enemy/EnemyState.hpp"

namespace ecos {

class SceneRenderer;

class TileMap;

class Enemy : public ISoundListener {
public:
    explicit Enemy(std::vector<sf::Vector2f> patrolPoints);

    void update(float fixedDeltaTime, sf::Vector2f playerPosition, const TileMap& map);
    void render(const SceneRenderer& renderer) const;

    sf::Vector2f soundListenerPosition() const override { return m_position; }
    void onSound(const SoundEvent& event, float perceivedIntensity) override;

    sf::Vector2f position() const { return m_position; }
    const char* currentStateName() const { return m_state->name(); }

    void transitionTo(std::unique_ptr<EnemyState> nextState);

    // Sigue una ruta de A* y devuelve true al llegar al objetivo.
    bool moveToward(sf::Vector2f target, float speed, float fixedDeltaTime, const TileMap& map);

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
    static constexpr float kHalfSize = 18.f;
    // Si el objetivo se movio mas que esto desde el ultimo calculo, se
    // recalcula la ruta (evita recalcular A* cada frame mientras se
    // persigue a un jugador que se mueve poco a poco).
    static constexpr float kRepathThreshold = 24.f;

private:
    void ensurePath(sf::Vector2f target, const TileMap& map);

    sf::Vector2f m_position;
    std::vector<sf::Vector2f> m_patrolPoints;
    std::size_t m_patrolIndex = 0;

    std::unique_ptr<EnemyState> m_state;

    // Estado de la ruta actual, recalculada bajo demanda.
    std::vector<sf::Vector2f> m_path;
    std::size_t m_pathIndex = 0;
    sf::Vector2f m_pathTarget{};
    const TileMap* m_pathMap = nullptr;
    std::size_t m_pathMapRevision = 0;
    bool m_pathComputed = false;
    bool m_targetReachable = false;
};

}  // namespace ecos
