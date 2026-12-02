#pragma once

#include <memory>

#include <SFML/Graphics/Color.hpp>

#include "ecos/audio/SoundEvent.hpp"

namespace ecos {

class Enemy;
class TileMap;

class EnemyState {
public:
    virtual ~EnemyState() = default;

    virtual void enter(Enemy& /*enemy*/) {}

    virtual std::unique_ptr<EnemyState> update(Enemy& enemy, float fixedDeltaTime,
                                                sf::Vector2f playerPosition,
                                                const TileMap& map) = 0;

    virtual std::unique_ptr<EnemyState> onSound(Enemy& /*enemy*/,
                                                 const SoundEvent& /*event*/,
                                                 float /*perceivedIntensity*/) {
        return nullptr;
    }

    virtual bool isChasing() const { return false; }
    virtual bool isFollowingTrap() const { return false; }
    virtual sf::Color debugColor() const { return sf::Color(150, 150, 150); }
    virtual const char* name() const = 0;
};

}  // namespace ecos