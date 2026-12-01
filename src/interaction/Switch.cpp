#include "ecos/interaction/Switch.hpp"

#include "ecos/puzzle/PuzzleController.hpp"

#include "ecos/render/SceneRenderer.hpp"

namespace ecos {

Switch::Switch(sf::Vector2f position, int id, PuzzleController* controller)
    : m_position(position), m_id(id), m_controller(controller) {}

void Switch::render(const SceneRenderer& renderer) const {
    renderer.drawSwitch(m_position, m_pressed, m_id);
}

void Switch::onInteract(Player& player, TileMap& map) {
    if (m_controller != nullptr) m_controller->onSwitchPressed(m_id, player, map);
}

}  // namespace ecos
