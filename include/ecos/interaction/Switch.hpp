#pragma once

#include "ecos/interaction/Interactable.hpp"

namespace ecos {

class PuzzleController;

class Switch : public Interactable {
public:
    Switch(sf::Vector2f position, int id, PuzzleController* controller);

    sf::Vector2f position() const override { return m_position; }
    void render(const SceneRenderer& renderer, float visibility = 1.f) const override;
    void onInteract(Player& player, TileMap& map) override;

    int id() const { return m_id; }
    void setPressed(bool pressed) { m_pressed = pressed; }

private:
    sf::Vector2f m_position;
    int m_id;
    PuzzleController* m_controller;  // no propietario
    bool m_pressed = false;
};

}  // namespace ecos
