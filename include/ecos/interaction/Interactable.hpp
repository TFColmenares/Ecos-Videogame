#pragma once

#include <SFML/System/Vector2.hpp>

namespace ecos {

class SceneRenderer;

class Player;
class TileMap;

// Interfaz comun para cualquier objeto con el que el jugador pueda
// interactuar (llaves, interruptores, y lo que venga despues: palancas,
// objetos de historia...). Game trata a todos por igual a traves de
// esta interfaz, sin saber que tipo concreto es cada uno.
class Interactable {
public:
    virtual ~Interactable() = default;

    virtual sf::Vector2f position() const = 0;

    // false si ya no tiene sentido interactuar (una llave ya recogida).
    virtual bool isActive() const { return true; }

    virtual void render(const SceneRenderer& renderer, float visibility = 1.f) const = 0;
    virtual void onInteract(Player& player, TileMap& map) = 0;
};

}  // namespace ecos
