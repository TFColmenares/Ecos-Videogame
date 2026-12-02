#pragma once

#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <optional>
#include <vector>

#include "ecos/entity/Movement.hpp"

namespace ecos {

class GameAudio {
public:
    GameAudio();

    void startMenu();
    void startLevel(std::size_t enemyCount);
    void setLevelPaused(bool paused);
    void stopAll();
    void playVictory();
    void playGameOver();
    void playEcho();
    void playPlayerStep(MovementMode mode);
    void updateEnemyStep(std::size_t index, float displacement, sf::Vector2f offset,
                         float echoVisibility, MovementMode mode);

private:
    struct EnemyVoice {
        std::optional<sf::Sound> sound;
        float distanceWalked = 0.f;
        bool alternateStep = false;
    };

    sf::SoundBuffer m_playerBuffer;
    sf::SoundBuffer m_enemyBuffer;
    sf::SoundBuffer m_victoryBuffer;
    sf::SoundBuffer m_gameOverBuffer;
    sf::SoundBuffer m_echoBuffer;
    std::optional<sf::Sound> m_playerStep;
    std::optional<sf::Sound> m_victory;
    std::optional<sf::Sound> m_gameOver;
    std::optional<sf::Sound> m_echo;
    std::vector<EnemyVoice> m_enemyVoices;
    sf::Music m_menu;
    sf::Music m_ambient;
    bool m_enemyReady = false;
    bool m_menuReady = false;
    bool m_ambientReady = false;
    bool m_alternatePlayerStep = false;
};

}  // namespace ecos
