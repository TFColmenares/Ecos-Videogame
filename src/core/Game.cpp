#include "ecos/core/Game.hpp"

#include <SFML/Window/VideoMode.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "ecos/core/Time.hpp"

namespace ecos {

namespace {
std::string resolveMapPath() {
    const std::array<std::string, 2> candidates = {
        std::string(ECOS_ASSETS_DIR) + "/maps/test_room.txt",
        std::string("tests/test_room.txt")};

    for (const std::string& candidate : candidates) {
        std::ifstream file(candidate);
        if (file.is_open()) return candidate;
    }

    return std::string(ECOS_ASSETS_DIR) + "/maps/test_room.txt";
}

float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const sf::Vector2f d = a - b;
    return std::sqrt(d.x * d.x + d.y * d.y);
}
}  // namespace

Game::Game()
    : m_window(sf::VideoMode({1280u, 720u}), "Ecos", sf::Style::Default,
               sf::State::Windowed, sf::ContextSettings{24, 0, 4}),
      m_enemy(std::vector<sf::Vector2f>{{300.f, 450.f}, {900.f, 450.f}}),
      m_switchPuzzle(std::vector<int>{0, 1, 2}, /*targetDoorId=*/'1') {
    if (!m_window.isOpen() || m_window.getSettings().depthBits == 0) {
        throw std::runtime_error("No se pudo crear una ventana OpenGL con buffer de profundidad.");
    }
    m_window.setFramerateLimit(144);
    m_window.setKeyRepeatEnabled(false);

    const std::string mapPath = resolveMapPath();
    if (!m_tileMap.loadFromFile(mapPath)) {
        std::cerr << "[Game] No se pudo cargar el mapa: " << mapPath << '\n';
    }

    m_soundSystem.setTileMap(&m_tileMap);
    m_soundSystem.subscribe(&m_enemy);

    // Reservar antes de llenar: m_interactables y PuzzleController
    // guardan punteros a estos elementos, y un vector que crece sin
    // reserva podria reubicarlos en memoria, invalidando esos punteros.
    m_keys.reserve(1);
    m_switches.reserve(3);

    m_keys.emplace_back(sf::Vector2f{224.f, 160.f}, /*doorId=*/'1');

    const std::vector<sf::Vector2f> switchPositions{
        {416.f, 160.f}, {608.f, 160.f}, {800.f, 160.f}};
    for (std::size_t i = 0; i < switchPositions.size(); ++i) {
        m_switches.emplace_back(switchPositions[i], static_cast<int>(i), &m_switchPuzzle);
    }
    for (Switch& sw : m_switches) {
        m_switchPuzzle.registerSwitch(&sw);
    }

    for (Key& key : m_keys) m_interactables.push_back(&key);
    for (Switch& sw : m_switches) m_interactables.push_back(&sw);
}

void Game::run() {
    while (m_window.isOpen()) {
        processEvents();
        if (!m_window.isOpen()) break;

        float frameTime = m_clock.restart().asSeconds();
        frameTime = std::min(frameTime, kMaxFrameTime);
        m_accumulator += frameTime;

        while (m_accumulator >= kFixedTimeStep) {
            update(kFixedTimeStep);
            m_accumulator -= kFixedTimeStep;
        }

        render();
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::Escape) {
                m_window.close();
            }
            if (keyPressed->code == sf::Keyboard::Key::E) {
                emitEcho();
            }
            if (keyPressed->code == sf::Keyboard::Key::F) {
                handleInteract();
            }
        }
    }
}

void Game::emitEcho() {
    const SoundEvent event{m_player.position(), kEchoIntensity, kEchoRadius, SoundType::Echo};
    m_soundSystem.emit(event);

    m_lastEchoPosition = event.position;
    m_echoVisualTimer = kEchoVisualDuration;
}

void Game::updateFootsteps(float fixedDeltaTime) {
    if (!m_player.isMoving()) return;

    m_footstepTimer -= fixedDeltaTime;
    if (m_footstepTimer <= 0.f) {
        m_soundSystem.emit(m_player.position(), kFootstepIntensity, kFootstepRadius,
                            SoundType::Footstep);
        m_footstepTimer = kFootstepInterval;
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

    if (closest != nullptr) {
        closest->onInteract(m_player, m_tileMap);
    }
}

void Game::checkWinLoseConditions() {
    if (!m_hasWon && m_tileMap.isExitAt(m_player.position())) {
        m_hasWon = true;
        std::cout << "[Game] Has llegado a la salida. Fin del recorrido.\n";
    }

    const bool isChasing = std::string(m_enemy.currentStateName()) == "CHASING";
    if (isChasing) {
        const float distance = distanceBetween(m_enemy.position(), m_player.position());
        if (distance <= kCatchDistance && !m_caughtThisChase) {
            m_caughtThisChase = true;
            std::cout << "[Game] La criatura te ha atrapado.\n";
        }
    } else {
        m_caughtThisChase = false;
    }
}

void Game::update(float fixedDeltaTime) {
    m_player.handleInput();
    m_player.update(fixedDeltaTime, m_tileMap);

    updateFootsteps(fixedDeltaTime);
    m_enemy.update(fixedDeltaTime, m_player.position(), m_tileMap);

    checkWinLoseConditions();

    if (m_echoVisualTimer >= 0.f) {
        m_echoVisualTimer -= fixedDeltaTime;
    }
}

void Game::render() {
    if (!m_renderer.beginFrame(m_window, m_player.position())) return;

    m_tileMap.render(m_renderer);
    for (const Interactable* interactable : m_interactables) {
        interactable->render(m_renderer);
    }
    m_enemy.render(m_renderer);
    m_player.render(m_renderer);

    if (m_echoVisualTimer >= 0.f) {
        const float progress = 1.f - m_echoVisualTimer / kEchoVisualDuration;
        m_renderer.drawEcho(m_lastEchoPosition, progress * kEchoRadius, 1.f - progress);
    }

    m_window.display();
}

}  // namespace ecos
