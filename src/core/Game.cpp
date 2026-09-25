#include "ecos/core/Game.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>

#include "ecos/core/Time.hpp"

namespace ecos {

namespace {
const char* kMapPath = ECOS_ASSETS_DIR "/maps/test_room.txt";
}  // namespace

Game::Game()
    : m_window(sf::VideoMode({1280u, 720u}), "Ecos"),
      m_camera(sf::FloatRect({0.f, 0.f}, {1280.f, 720.f})),
    m_enemy(std::vector<sf::Vector2f>{{300.f, 608.f}, {900.f, 608.f}}) {
    m_window.setFramerateLimit(144);

    if (!m_tileMap.loadFromFile(kMapPath)) {
        std::cerr << "[Game] No se pudo cargar el mapa: " << kMapPath << '\n';
    }

    m_soundSystem.setTileMap(&m_tileMap);
    m_soundSystem.subscribe(&m_enemy);
}

void Game::run() {
    while (m_window.isOpen()) {
        processEvents();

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

void Game::update(float fixedDeltaTime) {
    m_player.handleInput();
    m_player.update(fixedDeltaTime, m_tileMap);

    m_camera.setCenter(m_player.position());

    updateFootsteps(fixedDeltaTime);
    m_enemy.update(fixedDeltaTime, m_player.position(), m_tileMap);

    if (m_echoVisualTimer >= 0.f) {
        m_echoVisualTimer -= fixedDeltaTime;
    }
}

void Game::render() {
    m_window.clear(sf::Color(20, 20, 25));
    m_window.setView(m_camera);

    m_tileMap.render(m_window);

    if (m_echoVisualTimer >= 0.f) {
        const float progress = 1.f - (m_echoVisualTimer / kEchoVisualDuration);
        const float waveRadius = progress * kEchoRadius;

        sf::CircleShape wave(waveRadius);
        wave.setOrigin({waveRadius, waveRadius});
        wave.setPosition(m_lastEchoPosition);
        wave.setFillColor(sf::Color::Transparent);
        wave.setOutlineThickness(2.f);

        const auto alpha = static_cast<std::uint8_t>(255.f * (1.f - progress));
        wave.setOutlineColor(sf::Color(120, 200, 255, alpha));
        m_window.draw(wave);
    }

    m_enemy.render(m_window);
    m_player.render(m_window);

    m_window.display();
}

}  // namespace ecos