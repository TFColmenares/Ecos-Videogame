#pragma once

#include <SFML/Graphics.hpp>

#include "ecos/audio/SoundSystem.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/entity/Player.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(float fixedDeltaTime);
    void render();

    void emitEcho();
    void updateFootsteps(float fixedDeltaTime);

    sf::RenderWindow m_window;
    sf::Clock        m_clock;
    float            m_accumulator = 0.f;

    TileMap m_tileMap;
    Player m_player;
    sf::View m_camera;

    SoundSystem m_soundSystem;
    Enemy m_enemy;

    float m_footstepTimer = 0.f;

    sf::Vector2f m_lastEchoPosition{};
    float m_echoVisualTimer = -1.f;

    static constexpr float kEchoIntensity = 100.f;
    static constexpr float kEchoRadius = 400.f;
    static constexpr float kEchoVisualDuration = 0.6f;

    static constexpr float kFootstepInterval = 0.4f;
    static constexpr float kFootstepIntensity = 25.f;
    static constexpr float kFootstepRadius = 140.f;
};

}  // namespace ecos