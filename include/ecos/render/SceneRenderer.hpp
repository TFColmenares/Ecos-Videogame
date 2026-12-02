#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

#include <chrono>
#include <cstddef>
#include <string_view>
#include <vector>

#include "ecos/entity/Movement.hpp"

namespace sf {
class Window;
}

namespace ecos {

struct LevelTime;

class SceneRenderer {
public:
    bool beginFrame(sf::Window& window, sf::Vector2f cameraTarget) const;

    void drawFloor(sf::Vector2f center, bool alternate) const;
    void drawWall(sf::Vector2f center, bool alternate, float visibility) const;
    void drawDoor(sf::Vector2f center, bool open, bool alternate, float visibility) const;
    void drawExit(sf::Vector2f center) const;
    void drawPlayer(sf::Vector2f position, sf::Vector2f facing, MovementPose pose) const;
    void drawCreature(sf::Vector2f position, sf::Vector2f facing, sf::Color stateColor,
                      float echoVisibility, MovementPose pose) const;
    void drawFog(sf::Vector2u windowSize, float elapsedTime, float viewRange) const;
    void drawKey(sf::Vector2f position, float visibility = 1.f) const;
    void drawSwitch(sf::Vector2f position, bool pressed, int id, float visibility = 1.f) const;
    void drawEcho(sf::Vector2f origin, float radius, float opacity) const;
    void drawNameEntry(sf::Vector2u windowSize, std::u32string_view name, bool required) const;
    void drawMainMenu(sf::Vector2u windowSize, std::u32string_view name, std::size_t level,
                      std::size_t page, const std::vector<LevelTime>& times) const;
    void drawLevelMenu(sf::Vector2u windowSize, std::size_t selected, std::size_t unlocked) const;
    void drawVictory(sf::Vector2u windowSize, std::size_t unlockedNextLevel,
                     std::chrono::milliseconds elapsed, bool saved) const;
    void drawGameOver(sf::Vector2u windowSize) const;
    void drawPauseMenu(sf::Vector2u windowSize, bool menuSelected) const;
    void drawTutorial(sf::Vector2u windowSize, std::string_view title, std::string_view instruction) const;
};

}  // namespace ecos
