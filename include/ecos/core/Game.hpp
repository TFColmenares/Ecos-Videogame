#pragma once

#include <SFML/System/Clock.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Window.hpp>
#include <chrono>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "ecos/audio/GameAudio.hpp"
#include "ecos/audio/SoundSystem.hpp"
#include "ecos/core/Leaderboard.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/entity/Player.hpp"
#include "ecos/interaction/Interactable.hpp"
#include "ecos/interaction/Key.hpp"
#include "ecos/interaction/SoundTrap.hpp"
#include "ecos/interaction/Switch.hpp"
#include "ecos/puzzle/PuzzleController.hpp"
#include "ecos/render/EchoPulse.hpp"
#include "ecos/render/SceneRenderer.hpp"
#include "ecos/world/Levels.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {

class Game {
public:
    Game();
    void run();

private:
    enum class Screen { NameEntry, MainMenu, LevelMenu, Playing, Paused, Victory, Defeat };

    void processEvents();
    void handleNameKey(sf::Keyboard::Key key);
    void handleRankingKey(sf::Keyboard::Key key);
    void handleLevelKey(sf::Keyboard::Key key);
    void handlePauseKey(sf::Keyboard::Key key);
    void showMainMenu();
    void startSelectedLevel();
    void update(float fixedDeltaTime);
    void render();
    void renderTutorial(sf::Vector2u windowSize) const;

    void emitEcho();
    void updateFootsteps(float fixedDeltaTime, sf::Vector2f previousPosition);
    void updateNexo(float fixedDeltaTime);
    void shiftNexoWalls();
    float terrainViewRadius() const;
    void handleInteract();
    void checkWinLoseConditions();

    sf::Window m_window;
    sf::Clock        m_clock;
    sf::Clock        m_levelClock;
    float            m_accumulator = 0.f;

    TileMap m_tileMap;
    Player m_player;
    SceneRenderer m_renderer;

    SoundSystem m_soundSystem;
    GameAudio m_audio;
    std::vector<Enemy> m_enemies;

    float m_footstepTimer = 0.f;

    std::vector<EchoPulse> m_echoes;
    float m_fogTime = 0.f;
    bool m_tutorialMoved = false;

    // Objetos interactivos: se reserva capacidad antes de llenar los
    // vectores para que las direcciones de sus elementos no cambien
    // (m_interactables y PuzzleController guardan punteros hacia ellos).
    std::vector<Key> m_keys;
    std::vector<Switch> m_switches;
    PuzzleController m_switchPuzzle{{}, '\0'};
    std::vector<Interactable*> m_interactables;
    std::vector<SoundTrap> m_soundTraps;

    std::mt19937 m_random{std::random_device{}()};
    levels::NexoLayout m_nexoLayout{};
    float m_nexoWallTimer = 0.f;
    float m_decoyTimer = -1.f;

    Screen m_screen = Screen::NameEntry;
    bool m_pauseMenuSelected = false;
    std::u32string m_playerName;
    bool m_nameRequired = false;
    Leaderboard m_leaderboard;
    std::vector<LevelTime> m_rankTimes;
    std::size_t m_rankLevel = 0;
    std::size_t m_rankPage = 0;
    std::chrono::milliseconds m_completedTime{};
    bool m_timeSaved = false;
    std::size_t m_selectedLevel = 0;
    std::size_t m_highestUnlocked = 0;
    std::size_t m_unlockedNextLevel = 0;

    static constexpr float kEchoIntensity = 100.f;
    static constexpr float kEchoAudioRadius = 400.f;

    static constexpr float kFootstepInterval = 0.4f;
    static constexpr float kFootstepIntensity = 25.f;
    static constexpr float kFootstepRadius = 140.f;
    static constexpr float kRunFootstepInterval = 0.25f;
    static constexpr float kRunFootstepIntensity = 42.f;
    static constexpr float kRunFootstepRadius = 225.f;

    static constexpr float kInteractRadius = 56.f;
    static constexpr float kCatchDistance = 26.f;
};

}  // namespace ecos
