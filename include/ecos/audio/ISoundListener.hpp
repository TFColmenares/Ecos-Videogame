#pragma once

#include "ecos/audio/SoundEvent.hpp"

namespace ecos {

// Cualquier sistema que necesite reaccionar a sonidos (el enemigo, mas
// adelante; por ahora, un listener de depuracion) implementa esta interfaz
// y se suscribe al SoundSystem. Esto desacopla a quien produce el sonido
// (el jugador) de quien reacciona a el.
class ISoundListener {
public:
    virtual ~ISoundListener() = default;

    // Posicion desde la que este listener "escucha". El SoundSystem la usa
    // para calcular que tan fuerte le llega cada sonido.
    virtual sf::Vector2f soundListenerPosition() const = 0;

    // Se llama por cada sonido que llega con intensidad percibida > 0.
    virtual void onSound(const SoundEvent& event, float perceivedIntensity) = 0;
};

}  // namespace ecos