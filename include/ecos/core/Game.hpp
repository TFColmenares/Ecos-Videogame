#pragma once

#include <SFML/System/Clock.hpp>
#include <SFML/Window/Window.hpp>
#include <vector>

#include "ecos/audio/SoundSystem.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/entity/Player.hpp"
#include "ecos/interaction/Interactable.hpp"
#include "ecos/interaction/Key.hpp"
#include "ecos/interaction/Switch.hpp"
#include "ecos/puzzle/PuzzleController.hpp"
#include "ecos/render/SceneRenderer.hpp"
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
    void handleInteract();
    void checkWinLoseConditions();

    sf::Window m_window;
    sf::Clock        m_clock;
    float            m_accumulator = 0.f;

    TileMap m_tileMap;
    Player m_player;
    SceneRenderer m_renderer;

    SoundSystem m_soundSystem;
    Enemy m_enemy;

    float m_footstepTimer = 0.f;

    sf::Vector2f m_lastEchoPosition{};
    float m_echoVisualTimer = -1.f;

    // Objetos interactivos: se reserva capacidad antes de llenar los
    // vectores para que las direcciones de sus elementos no cambien
    // (m_interactables y PuzzleController guardan punteros hacia ellos).
    std::vector<Key> m_keys;
    std::vector<Switch> m_switches;
    PuzzleController m_switchPuzzle;
    std::vector<Interactable*> m_interactables;

    bool m_hasWon = false;
    bool m_caughtThisChase = false;

    static constexpr float kEchoIntensity = 100.f;
    static constexpr float kEchoRadius = 400.f;
    static constexpr float kEchoVisualDuration = 0.6f;

    static constexpr float kFootstepInterval = 0.4f;
    static constexpr float kFootstepIntensity = 25.f;
    static constexpr float kFootstepRadius = 140.f;

    static constexpr float kInteractRadius = 56.f;
    static constexpr float kCatchDistance = 26.f;
};

}  // namespace ecos
