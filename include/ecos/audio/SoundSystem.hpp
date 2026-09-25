#pragma once

#include <vector>

#include "ecos/audio/ISoundListener.hpp"
#include "ecos/audio/SoundEvent.hpp"

namespace ecos {

class TileMap;

class SoundSystem {
public:
    // Si se asigna un TileMap, la distancia entre el sonido y cada
    // listener respeta las paredes (TileMap::soundDistance) en vez de
    // ser una linea recta. SoundSystem no es dueño del mapa.
    void setTileMap(const TileMap* tileMap) { m_tileMap = tileMap; }

    void subscribe(ISoundListener* listener);
    void unsubscribe(ISoundListener* listener);

    void emit(const SoundEvent& event);
    void emit(sf::Vector2f position, float intensity, float radius, SoundType type);

    // Calcula la intensidad percibida a partir de una distancia ya
    // conocida. Estatica y pura: facil de probar sin listeners ni mapas.
    static float computeFalloff(const SoundEvent& event, float distance);

    // Distancia en linea recta, sin mapa. Se mantiene para pruebas y
    // para cuando no hay TileMap asignado.
    static float computePerceivedIntensity(const SoundEvent& event,
                                            sf::Vector2f listenerPosition);

private:
    float distanceTo(sf::Vector2f from, sf::Vector2f to) const;

    std::vector<ISoundListener*> m_listeners;
    const TileMap* m_tileMap = nullptr;
};

}  // namespace ecos