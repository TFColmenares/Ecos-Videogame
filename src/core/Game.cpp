#include "ecos/core/Game.hpp"

#include <SFML/Window/VideoMode.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>

#include "ecos/core/Time.hpp"
#include "ecos/render/FogVision.hpp"
#include "ecos/world/ArchiveLevel.hpp"
#include "ecos/world/Levels.hpp"

namespace ecos {

namespace {

constexpr std::size_t kLastLevel = levels::kLabels.size() - 1;
constexpr std::size_t kFirstEchoOnlyItemsLevel = 4;  // Nivel 5: Tuneles.

std::filesystem::path leaderboardPath() {
#ifdef _WIN32
    return std::filesystem::path(LR"(C:\Users\Lenovo\Desktop\Proyecto Uni\tiempos.tsv)");
#else
    if (const auto* directory = std::getenv("XDG_DATA_HOME"); directory && *directory) {
        return std::filesystem::path(directory) / "Ecos" / "tiempos.tsv";
    }
    if (const auto* home = std::getenv("HOME"); home && *home) {
        return std::filesystem::path(home) / ".local" / "share" / "Ecos" / "tiempos.tsv";
    }
    return {};
#endif
}

float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const sf::Vector2f d = a - b;
    return std::sqrt(d.x * d.x + d.y * d.y);
}
}  // namespace

Game::Game()
    : m_window(sf::VideoMode({1280u, 720u}), "Ecos", sf::Style::Default,
               sf::State::Windowed, sf::ContextSettings{24, 0, 4}),
      m_leaderboard(leaderboardPath()) {
    if (!m_window.isOpen() || m_window.getSettings().depthBits == 0) {
        throw std::runtime_error("No se pudo crear una ventana OpenGL con buffer de profundidad.");
    }
    m_window.setFramerateLimit(144);
    m_window.setKeyRepeatEnabled(false);
    m_soundSystem.setTileMap(&m_tileMap);
    m_audio.startMenu();
}

void Game::showMainMenu() {
    m_window.setTitle("Ecos");
    m_screen = Screen::MainMenu;
    m_leaderboard.reload();
    m_rankTimes = m_leaderboard.timesForLevel(m_rankLevel);
    m_rankPage = 0;
}

void Game::startSelectedLevel() {
    if (m_playerName.empty() || m_selectedLevel > m_highestUnlocked) return;
    const auto& level = levels::definition(m_selectedLevel);
    m_tileMap = levels::loadMap(level);
    m_player = Player(archive::tileCenter(level.spawn));
    for (Enemy& enemy : m_enemies) m_soundSystem.unsubscribe(&enemy);
    m_enemies.clear();
    m_enemies.reserve(level.patrols.size());
    for (const auto& route : level.patrols) m_enemies.emplace_back(route, level.enemy);
    for (Enemy& enemy : m_enemies) m_soundSystem.subscribe(&enemy);
    const bool nexo = m_selectedLevel == levels::kNexoIndex;
    m_nexoLayout = {};
    m_nexoWallTimer = levels::kNexoWallInterval;
    m_decoyTimer = -1.f;
    if (nexo) {
        m_nexoLayout = levels::makeNexoLayout(m_random);
        shiftNexoWalls();
    }
    const auto key = nexo ? m_nexoLayout.key : level.key;
    const auto& switchTiles = nexo ? m_nexoLayout.switches : level.switches;
    std::vector<int> order(switchTiles.size());
    std::iota(order.begin(), order.end(), 0);
    m_switchPuzzle = PuzzleController(std::move(order), level.puzzleDoor);

    m_interactables.clear();
    m_keys.clear();
    m_switches.clear();
    m_keys.emplace_back(archive::tileCenter(key), level.keyDoor);
    m_interactables.push_back(&m_keys.back());

    // Los punteros se registran despues de construir todos los interruptores.
    for (std::size_t i = 0; i < switchTiles.size(); ++i) {
        m_switches.emplace_back(archive::tileCenter(switchTiles[i]), static_cast<int>(i), &m_switchPuzzle);
    }
    for (Switch& button : m_switches) {
        m_switchPuzzle.registerSwitch(&button);
        m_interactables.push_back(&button);
    }

    m_soundTraps.clear();
    for (const auto tile : level.traps) {
        m_soundTraps.emplace_back(archive::tileCenter(tile));
    }

    m_footstepTimer = 0.f;
    m_echoes.clear();
    m_fogTime = 0.f;
    m_tutorialMoved = false;
    m_accumulator = 0.f;
    m_unlockedNextLevel = 0;
    m_window.setTitle(level.windowTitle);
    m_audio.startLevel(m_enemies.size());
    m_screen = Screen::Playing;
    m_levelClock.restart();
    m_clock.restart();
}

void Game::handleNameKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Backspace && !m_playerName.empty()) {
        m_playerName.pop_back();
    }
    if (key != sf::Keyboard::Key::Enter) return;

    m_playerName = normalizePlayerName(m_playerName);
    m_nameRequired = m_playerName.empty();
    if (!m_nameRequired) showMainMenu();
}

void Game::handleRankingKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Enter) {
        m_screen = Screen::LevelMenu;
        return;
    }

    const auto previousLevel = m_rankLevel;
    if (key == sf::Keyboard::Key::Left && m_rankLevel > 0) --m_rankLevel;
    if (key == sf::Keyboard::Key::Right && m_rankLevel < kLastLevel) ++m_rankLevel;
    if (m_rankLevel != previousLevel) {
        m_rankTimes = m_leaderboard.timesForLevel(m_rankLevel);
        m_rankPage = 0;
    }

    if (key == sf::Keyboard::Key::Up && m_rankPage > 0) --m_rankPage;
    if (key == sf::Keyboard::Key::Down &&
        (m_rankPage + 1) * kTimesPerPage < m_rankTimes.size()) {
        ++m_rankPage;
    }
}

void Game::handleLevelKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Backspace) {
        showMainMenu();
        return;
    }
    if ((key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::W) && m_selectedLevel > 0) {
        --m_selectedLevel;
    } else if (key == sf::Keyboard::Key::Down || key == sf::Keyboard::Key::S) {
        m_selectedLevel = std::min(m_selectedLevel + 1, m_highestUnlocked);
    } else if (key == sf::Keyboard::Key::Enter) {
        startSelectedLevel();
    }
}

void Game::handlePauseKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    if (key == Key::Escape || (key == Key::Enter && !m_pauseMenuSelected)) {
        m_audio.setLevelPaused(false);
        m_levelClock.start();
        m_clock.restart();
        m_screen = Screen::Playing;
    } else if (key == Key::Up || key == Key::W) {
        m_pauseMenuSelected = false;
    } else if (key == Key::Down || key == Key::S) {
        m_pauseMenuSelected = true;
    } else if (key == Key::Enter) {
        m_rankLevel = m_selectedLevel;
        m_audio.startMenu();
        showMainMenu();
    }
}

void Game::run() {
    while (m_window.isOpen()) {
        processEvents();
        if (!m_window.isOpen()) break;

        if (m_screen == Screen::Playing) {
            const float frameTime = std::min(m_clock.restart().asSeconds(), kMaxFrameTime);
            m_accumulator += frameTime;

            while (m_screen == Screen::Playing && m_accumulator >= kFixedTimeStep) {
                update(kFixedTimeStep);
                m_accumulator -= kFixedTimeStep;
            }
        }

        render();
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        const auto* key = event->getIf<sf::Event::KeyPressed>();
        const bool escape = key != nullptr && key->code == sf::Keyboard::Key::Escape;
        if (event->is<sf::Event::Closed>() || (escape && m_screen != Screen::Playing &&
                                                  m_screen != Screen::Paused)) {
            m_audio.stopAll();
            m_window.close();
            return;
        }
        if (m_screen == Screen::NameEntry) {
            if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
                const auto character = playerNameCharacter(text->unicode);
                if (character != U'\0' && m_playerName.size() < kMaxPlayerNameLength) {
                    m_playerName.push_back(character);
                    m_nameRequired = false;
                }
            }
            if (key != nullptr) handleNameKey(key->code);
            continue;
        }
        if (key == nullptr) continue;

        if (m_screen == Screen::MainMenu) {
            handleRankingKey(key->code);
        } else if (m_screen == Screen::LevelMenu) {
            handleLevelKey(key->code);
        } else if (m_screen == Screen::Playing) {
            if (escape) {
                m_levelClock.stop();
                m_audio.setLevelPaused(true);
                m_pauseMenuSelected = false;
                m_screen = Screen::Paused;
            } else if (key->code == sf::Keyboard::Key::E) {
                emitEcho();
            } else if (key->code == sf::Keyboard::Key::F) {
                handleInteract();
            }
        } else if (m_screen == Screen::Paused) {
            handlePauseKey(key->code);
        } else if (key->code == sf::Keyboard::Key::Enter) {
            m_rankLevel = m_selectedLevel;
            if (m_screen == Screen::Victory) {
                m_selectedLevel = std::min(m_selectedLevel + 1, m_highestUnlocked);
            }
            m_audio.startMenu();
            showMainMenu();
        }
    }
}

float Game::terrainViewRadius() const {
    return m_selectedLevel == levels::kNexoIndex ? levels::kNexoViewRadius : kTerrainVisibilityRadius;
}

void Game::emitEcho() {
    const SoundEvent event{m_player.position(), kEchoIntensity, kEchoAudioRadius, SoundType::Echo};
    m_soundSystem.emit(event);

    m_echoes.emplace_back(event.position, terrainViewRadius());
    m_audio.playEcho();
}

void Game::updateFootsteps(float fixedDeltaTime, sf::Vector2f previousPosition) {
    if (m_player.position() == previousPosition) return;

    const auto mode = m_player.movementMode();
    const bool running = mode == MovementMode::Running;
    const float interval = running ? kRunFootstepInterval : kFootstepInterval;
    m_footstepTimer = std::min(m_footstepTimer, interval) - fixedDeltaTime;
    if (m_footstepTimer <= 0.f) {
        const float intensity = running ? kRunFootstepIntensity : kFootstepIntensity;
        const float radius = running ? kRunFootstepRadius : kFootstepRadius;
        m_soundSystem.emit(m_player.position(), intensity, radius, SoundType::Footstep);
        m_audio.playPlayerStep(mode);
        m_footstepTimer = interval;
    }
}

void Game::handleInteract() {
    Interactable* closest = nullptr;
    float closestDistance = std::numeric_limits<float>::infinity();

    for (Interactable* interactable : m_interactables) {
        if (!interactable->isActive()) continue;

        const float distance = distanceBetween(m_player.position(), interactable->position());
        if (distance <= kInteractRadius && distance < closestDistance) {
            closest = interactable;
            closestDistance = distance;
        }
    }

    if (m_selectedLevel == levels::kNexoIndex && m_decoyTimer < 0.f &&
        m_tileMap.worldToTile(m_player.position()).y <= levels::kNexoDecoyApproach.y) {
        const auto decoy = archive::tileCenter(levels::kNexoDecoyApproach);
        const float distance = distanceBetween(m_player.position(), decoy);
        if (distance <= kInteractRadius && distance < closestDistance) {
            m_decoyTimer = levels::kNexoDecoyDelay;
            return;
        }
    }
    if (closest != nullptr) {
        closest->onInteract(m_player, m_tileMap);
    }
}

void Game::shiftNexoWalls() {
    const sf::Vector2f margin{Enemy::kHalfSize, Enemy::kHalfSize};
    std::vector<sf::FloatRect> occupied;
    occupied.emplace_back(m_player.position() - margin, margin * 2.f);
    for (const Enemy& enemy : m_enemies) {
        occupied.emplace_back(enemy.position() - margin, margin * 2.f);
    }
    levels::shiftNexoWalls(m_tileMap, m_nexoLayout, occupied, m_random);
}

void Game::updateNexo(float fixedDeltaTime) {
    m_nexoWallTimer -= fixedDeltaTime;
    if (m_nexoWallTimer <= 0.f) {
        shiftNexoWalls();
        m_nexoWallTimer += levels::kNexoWallInterval;
    }

    if (m_decoyTimer <= 0.f) return;
    m_decoyTimer = std::max(0.f, m_decoyTimer - fixedDeltaTime);
    if (m_decoyTimer == 0.f) {
        const auto source = archive::tileCenter(levels::kNexoDecoyApproach);
        m_soundSystem.emit(source, 100.f, 0.f, SoundType::Trap);
    }
}

void Game::checkWinLoseConditions() {
    const bool caught = std::any_of(m_enemies.begin(), m_enemies.end(), [&](const Enemy& enemy) {
        return enemy.isChasing() && distanceBetween(enemy.position(), m_player.position()) <= kCatchDistance;
    });
    if (caught) {
        m_audio.stopAll();
        m_screen = Screen::Defeat;
        m_audio.playGameOver();
        std::cout << "[Game] La criatura te ha atrapado.\n";
    } else if (m_tileMap.isExitAt(m_player.position())) {
        m_completedTime = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::microseconds{m_levelClock.getElapsedTime().asMicroseconds()});
        m_audio.stopAll();
        m_screen = Screen::Victory;
        m_audio.playVictory();
        m_timeSaved = m_leaderboard.record(m_selectedLevel, m_playerName, m_completedTime);
        if (!m_timeSaved) std::cerr << "[Game] No se pudo guardar el tiempo.\n";
        if (m_selectedLevel == m_highestUnlocked && m_selectedLevel < kLastLevel) {
            ++m_highestUnlocked;
            m_unlockedNextLevel = m_highestUnlocked + 1;
        }
        std::cout << "[Game] Has llegado a la salida. Fin del recorrido.\n";
    }
}

void Game::update(float fixedDeltaTime) {
    const auto previousPosition = m_player.position();
    m_player.handleInput();
    m_player.update(fixedDeltaTime, m_tileMap);
    if (m_selectedLevel == 0 && !m_tutorialMoved) {
        const auto start = archive::tileCenter(levels::definition(0).spawn);
        m_tutorialMoved = distanceBetween(m_player.position(), start) >= TileMap::kTileSize * 0.5f;
    }

    updateFootsteps(fixedDeltaTime, previousPosition);
    if (m_selectedLevel == levels::kNexoIndex) updateNexo(fixedDeltaTime);
    for (SoundTrap& trap : m_soundTraps) {
        trap.update(m_player.position(), m_soundSystem);
    }
    const float revealRange = std::min(terrainViewRadius(), kCreatureDetectionRadius);
    for (std::size_t i = 0; i < m_enemies.size(); ++i) {
        auto& enemy = m_enemies[i];
        const auto previousEnemyPosition = enemy.position();
        enemy.update(fixedDeltaTime, m_player.position(), m_tileMap);
        const float reveal = creatureEchoVisibility(m_player.position(), enemy.position(), m_echoes, revealRange);
        m_audio.updateEnemyStep(i, (enemy.position() - previousEnemyPosition).length(),
                                enemy.position() - m_player.position(), reveal, enemy.movementMode());
    }

    checkWinLoseConditions();

    m_fogTime += fixedDeltaTime;
    for (EchoPulse& echo : m_echoes) echo.advance(fixedDeltaTime);
    m_echoes.erase(std::remove_if(m_echoes.begin(), m_echoes.end(),
                                 [](const EchoPulse& echo) { return echo.expired(); }),
                   m_echoes.end());
}

void Game::renderTutorial(sf::Vector2u windowSize) const {
    const auto& level = levels::definition(0);
    if (m_switchPuzzle.isSolved()) {
        m_renderer.drawTutorial(windowSize, "SEGUNDA PUERTA ABIERTA",
                                 "BUSCA LA SALIDA Y EVITA A LA CRIATURA");
    } else if (m_player.hasKey(level.keyDoor)) {
        m_renderer.drawTutorial(windowSize, "LOS BOTONES ABREN LA SEGUNDA PUERTA",
                                 "PULSA F EN I  II  III EN ORDEN");
    } else if (m_tutorialMoved) {
        m_renderer.drawTutorial(windowSize, "LA LLAVE ABRE LA PRIMERA PUERTA",
                                 "BUSCA LA LLAVE DORADA Y PULSA F");
    } else {
        m_renderer.drawTutorial(windowSize, "WASD O FLECHAS PARA MOVERTE",
                                 "SHIFT PARA CORRER  E PARA USAR EL ECO");
    }
}

void Game::render() {
    if (!m_renderer.beginFrame(m_window, m_player.position())) return;
    const auto windowSize = m_window.getSize();
    if (m_screen == Screen::NameEntry) {
        m_renderer.drawNameEntry(windowSize, m_playerName, m_nameRequired);
    } else if (m_screen == Screen::MainMenu) {
        m_renderer.drawMainMenu(windowSize, m_playerName, m_rankLevel, m_rankPage, m_rankTimes);
    } else if (m_screen == Screen::LevelMenu) {
        m_renderer.drawLevelMenu(windowSize, m_selectedLevel, m_highestUnlocked);
    } else if (m_screen == Screen::Defeat) {
        m_renderer.drawGameOver(windowSize);
    }
    if (m_screen != Screen::Playing && m_screen != Screen::Paused && m_screen != Screen::Victory) {
        m_window.display();
        return;
    }

    const auto viewer = m_player.position();
    const bool nexo = m_selectedLevel == levels::kNexoIndex;
    const bool echoOnlyItems = m_selectedLevel >= kFirstEchoOnlyItemsLevel;
    const float viewRange = terrainViewRadius();
    const auto drawInteractables = [&] {
        for (const Interactable* interactable : m_interactables) {
            float visibility = 1.f;
            if (echoOnlyItems) {
                const auto position = interactable->position();
                if ((position - viewer).lengthSquared() > viewRange * viewRange) continue;
                visibility = strongestEchoAt(m_echoes, position);
                if (visibility <= 0.f) continue;
            }
            interactable->render(m_renderer, visibility);
        }
    };

    m_tileMap.renderTerrain(m_renderer);
    if (!echoOnlyItems) drawInteractables();
    m_player.render(m_renderer);
    const auto drawEchoes = [&] {
        for (const EchoPulse& echo : m_echoes) {
            m_renderer.drawEcho(echo.origin(), echo.waveRadius(), echo.waveOpacity());
        }
    };
    if (nexo) drawEchoes();
    m_renderer.drawFog(windowSize, m_fogTime, viewRange);

    m_tileMap.renderEchoGeometry(m_renderer, m_echoes, viewer,
                                 nexo ? viewRange : std::numeric_limits<float>::infinity());
    if (echoOnlyItems) drawInteractables();
    for (const Enemy& enemy : m_enemies) {
        const float visibility = creatureEchoVisibility(
            viewer, enemy.position(), m_echoes, std::min(viewRange, kCreatureDetectionRadius));
        enemy.render(m_renderer, visibility);
    }
    if (!nexo) drawEchoes();

    if (m_screen == Screen::Victory) {
        m_renderer.drawVictory(windowSize, m_unlockedNextLevel, m_completedTime, m_timeSaved);
    } else if (m_screen == Screen::Paused) {
        m_renderer.drawPauseMenu(windowSize, m_pauseMenuSelected);
    } else if (m_selectedLevel == 0) {
        renderTutorial(windowSize);
    }
    m_window.display();
}

}  // namespace ecos
