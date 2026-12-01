#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class Window;
}

namespace ecos {

class SceneRenderer {
public:
    bool beginFrame(sf::Window& window, sf::Vector2f cameraTarget) const;

    void drawFloor(sf::Vector2f center, bool alternate) const;
    void drawWall(sf::Vector2f center) const;
    void drawDoor(sf::Vector2f center, bool open) const;
    void drawExit(sf::Vector2f center) const;
    void drawPlayer(sf::Vector2f position) const;
    void drawCreature(sf::Vector2f position, sf::Color stateColor) const;
    void drawKey(sf::Vector2f position) const;
    void drawSwitch(sf::Vector2f position, bool pressed, int id) const;
    void drawEcho(sf::Vector2f origin, float radius, float opacity) const;
};

}  // namespace ecos
