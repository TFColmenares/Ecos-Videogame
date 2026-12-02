#pragma once

#include "ecos/interaction/Interactable.hpp"

namespace ecos {

// Al recogerla, abre inmediatamente la puerta con el id correspondiente.
class Key : public Interactable {
public:
    Key(sf::Vector2f position, char doorId);

    sf::Vector2f position() const override { return m_position; }
    bool isActive() const override { return !m_collected; }
    void render(const SceneRenderer& renderer, float visibility = 1.f) const override;
    void onInteract(Player& player, TileMap& map) override;

    char doorId() const { return m_doorId; }

private:
    sf::Vector2f m_position;
    char m_doorId;
    bool m_collected = false;
};

}  // namespace ecos
