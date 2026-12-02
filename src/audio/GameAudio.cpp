#include "ecos/audio/GameAudio.hpp"

#include <algorithm>
#include <filesystem>

#include "ecos/render/FogVision.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {
namespace {

constexpr float kEnemyWalkStride = 54.f;
constexpr float kEnemyRunStride = 48.f;

void loadEffect(sf::SoundBuffer& buffer, std::optional<sf::Sound>& effect,
                const std::filesystem::path& path, float volume) {
    if (!buffer.loadFromFile(path)) return;
    effect.emplace(buffer);
    effect->setSpatializationEnabled(false);
    effect->setVolume(volume);
}

bool loadLoop(sf::Music& music, const std::filesystem::path& path) {
    if (!music.openFromFile(path)) return false;
    music.setLooping(true);
    music.setSpatializationEnabled(false);
    music.setVolume(32.f);
    return true;
}

}  // namespace

GameAudio::GameAudio() {
    const auto directory = std::filesystem::path(ECOS_ASSETS_DIR) / "audio";

    if (m_playerBuffer.loadFromFile(directory / "pasos_jugador.wav")) {
        m_playerStep.emplace(m_playerBuffer);
        m_playerStep->setSpatializationEnabled(false);
    }
    m_enemyReady = m_enemyBuffer.loadFromFile(directory / "pasos_enemigo.wav");
    loadEffect(m_victoryBuffer, m_victory, directory / "victoria.wav", 65.f);
    loadEffect(m_gameOverBuffer, m_gameOver, directory / "game_over.wav", 65.f);
    loadEffect(m_echoBuffer, m_echo, directory / "eco.wav", 68.f);
    m_menuReady = loadLoop(m_menu, directory / "menu.wav");
    m_ambientReady = loadLoop(m_ambient, directory / "ambiente.wav");
}

void GameAudio::startMenu() {
    stopAll();
    if (m_menuReady) m_menu.play();
}

void GameAudio::startLevel(std::size_t enemyCount) {
    stopAll();
    m_enemyVoices.clear();
    m_enemyVoices.resize(enemyCount);
    m_alternatePlayerStep = false;
    if (m_enemyReady) {
        for (auto& voice : m_enemyVoices) {
            voice.sound.emplace(m_enemyBuffer);
            voice.sound->setRelativeToListener(true);
            voice.sound->setAttenuation(0.f);
        }
    }
    if (m_ambientReady) m_ambient.play();
}

void GameAudio::setLevelPaused(bool paused) {
    using Status = sf::SoundSource::Status;
    const auto updateSource = [paused](sf::SoundSource& source) {
        if (paused && source.getStatus() == Status::Playing) {
            source.pause();
        } else if (!paused && source.getStatus() == Status::Paused) {
            source.play();
        }
    };
    if (m_ambientReady) updateSource(m_ambient);
    if (m_playerStep) updateSource(*m_playerStep);
    if (m_echo) updateSource(*m_echo);
    for (auto& voice : m_enemyVoices) {
        if (voice.sound) updateSource(*voice.sound);
    }
}

void GameAudio::stopAll() {
    if (m_menuReady) m_menu.stop();
    if (m_ambientReady) m_ambient.stop();
    if (m_victory) m_victory->stop();
    if (m_gameOver) m_gameOver->stop();
    if (m_echo) m_echo->stop();
    if (m_playerStep) m_playerStep->stop();
    for (auto& voice : m_enemyVoices) {
        if (voice.sound) voice.sound->stop();
    }
}

void GameAudio::playVictory() {
    if (m_victory) m_victory->play();
}

void GameAudio::playGameOver() {
    if (m_gameOver) m_gameOver->play();
}

void GameAudio::playEcho() {
    if (m_echo) m_echo->play();
}

void GameAudio::playPlayerStep(MovementMode mode) {
    if (!m_playerStep) return;
    const bool running = mode == MovementMode::Running;
    m_playerStep->setVolume(running ? 72.f : 50.f);
    const float pitch = m_alternatePlayerStep ? 0.93f : 1.04f;
    m_playerStep->setPitch(running ? pitch * 1.12f : pitch);
    m_alternatePlayerStep = !m_alternatePlayerStep;
    m_playerStep->play();
}

void GameAudio::updateEnemyStep(std::size_t index, float displacement, sf::Vector2f offset,
                                float echoVisibility, MovementMode mode) {
    auto& voice = m_enemyVoices[index];
    if (!voice.sound) return;

    const bool running = mode == MovementMode::Running;
    const float stride = running ? kEnemyRunStride : kEnemyWalkStride;
    voice.distanceWalked += displacement;
    const bool step = displacement > 0.f && voice.distanceWalked >= stride;
    if (step) voice.distanceWalked -= stride;

    auto& sound = *voice.sound;
    if (echoVisibility <= 0.f) {
        if (sound.getStatus() != sf::SoundSource::Status::Stopped) sound.stop();
        return;
    }

    const float distanceRatio = std::min(offset.length() / kCreatureDetectionRadius, 1.f);
    sound.setVolume((running ? 78.f : 67.f) * (1.f - 0.62f * distanceRatio) * echoVisibility);
    sound.setPosition({offset.x / TileMap::kTileSize, 0.f, offset.y / TileMap::kTileSize});
    if (step) {
        const float pitch = voice.alternateStep ? 0.92f : 1.f;
        sound.setPitch(running ? pitch * 1.12f : pitch);
        voice.alternateStep = !voice.alternateStep;
        sound.play();
    }
}

}  // namespace ecos
