#pragma once

#include <vector>

#include "ecos/audio/ISoundListener.hpp"
#include "ecos/audio/SoundEvent.hpp"

namespace ecos {

// Sistema central de sonido: cualquier parte del juego puede "emitir" un
// sonido aqui, y cualquier ISoundListener suscrito sera notificado si
// queda dentro del radio del evento.
//
// Version actual: la atenuacion es por distancia en linea recta (sin
// paredes de por medio), porque todavia no existe un TileMap (llega en
// la Etapa 7). Cuando exista, computePerceivedIntensity es el unico lugar
// que habra que cambiar -por ejemplo, restando intensidad por cada pared
// atravesada mediante un BFS sobre la cuadricula- sin tocar a quienes
// emiten o escuchan sonidos.
class SoundSystem {
public:
    void subscribe(ISoundListener* listener);
    void unsubscribe(ISoundListener* listener);

    // Notifica a todos los listeners suscritos que esten dentro del radio.
    void emit(const SoundEvent& event);

    // Atajo equivalente al createSoundEvent(position, intensity) del
    // diseño original: construye el evento y lo emite en un solo paso.
    void emit(sf::Vector2f position, float intensity, float radius, SoundType type);

    // Calcula que tan fuerte percibe listenerPosition un evento dado,
    // con caida lineal desde intensity (en el origen) hasta 0 (en radius).
    // Publica y estatica porque es pura logica de calculo, sin estado:
    // eso la hace facil de probar de forma aislada, sin listeners reales.
    static float computePerceivedIntensity(const SoundEvent& event,
                                            sf::Vector2f listenerPosition);

private:
    std::vector<ISoundListener*> m_listeners;
};

}  // namespace ecos