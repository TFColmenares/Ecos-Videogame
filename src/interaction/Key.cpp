#include "ecos/interaction/Key.hpp"

#include <cctype>
#include <iostream>

#include "ecos/entity/Player.hpp"
#include "ecos/world/TileMap.hpp"

#include "ecos/render/SceneRenderer.hpp"

namespace ecos {

Key::Key(sf::Vector2f position, char doorId) : m_position(position), m_doorId(doorId) {}

void Key::render(const SceneRenderer& renderer, float visibility) const {
    if (isActive()) renderer.drawKey(m_position, visibility);
}

void Key::onInteract(Player& player, TileMap& map) {
    if (m_collected) return;

    player.collectKey(m_doorId);
    if (m_doorId != '\0' && !std::isspace(static_cast<unsigned char>(m_doorId))) {
        map.setDoorOpen(m_doorId, true);
    }

    m_collected = true;
    std::cout << "[Key] Llave recogida, puerta '" << m_doorId << "' abierta.\n";
}

}  // namespace ecos
