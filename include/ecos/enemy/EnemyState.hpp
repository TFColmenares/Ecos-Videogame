#pragma once

#include <memory>

#include <SFML/Graphics/Color.hpp>

#include "ecos/audio/SoundEvent.hpp"

namespace ecos {

class Enemy;

// Estado abstracto de la maquina de estados del enemigo (patron State).
// Cada estado concreto decide como se mueve el enemigo y cuando debe
// transicionar a otro estado, ya sea por el paso del tiempo (update)
// o por un sonido que el enemigo acaba de escuchar (onSound).
//
// Ambos metodos devuelven un puntero al siguiente estado si se debe
// transicionar, o nullptr si el enemigo se queda en el estado actual.
// Enemy es quien realmente cambia m_state y llama a enter() del nuevo
// estado; los estados nunca se modifican entre si directamente.
class EnemyState {
public:
    virtual ~EnemyState() = default;

    // Se llama una vez al entrar a este estado.
    virtual void enter(Enemy& /*enemy*/) {}

    virtual std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                                sf::Vector2f playerPosition) = 0;

    virtual std::unique_ptr<EnemyState> onSound(Enemy& /*enemy*/,
                                                 const SoundEvent& /*event*/,
                                                 float /*perceivedIntensity*/) {
        return nullptr;
    }

    // Usado por Enemy para no volver a entrar a Chase si ya esta en Chase.
    virtual bool isChasing() const { return false; }

    // Color de depuracion para distinguir el estado a simple vista.
    virtual sf::Color debugColor() const { return sf::Color(150, 150, 150); }

    virtual const char* name() const = 0;
};

}  // namespace ecos