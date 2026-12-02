#pragma once

#include <SFML/System/Vector2.hpp>

namespace ecos {

enum class SoundType {
    Footstep,
    Echo,
    Interaction,
    Door,
    Ambient,
    Trap
};

// Representa un sonido puntual que ocurrio en el mundo: donde, que tan
// fuerte fue en su origen, y hasta donde podria llegar a percibirse.
struct SoundEvent {
    sf::Vector2f position;
    float intensity = 0.f;  // "volumen" en el origen (sin unidad fisica real)
    float radius = 0.f;     // distancia maxima de los sonidos con alcance limitado
    SoundType type = SoundType::Footstep;
};

}  // namespace ecos