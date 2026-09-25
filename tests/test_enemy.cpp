#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "ecos/enemy/Enemy.hpp"
#include "ecos/world/TileMap.hpp"

using namespace ecos;

namespace {

std::vector<sf::Vector2f> samplePatrolPoints() {
    return {{100.f, 100.f}, {300.f, 100.f}};
}

TileMap openTestMap() {
    TileMap map;
    map.loadFromString(
        "######################\n"
        "#....................#\n"
        "#....................#\n"
        "#....................#\n"
        "#....................#\n"
        "######################\n");
    return map;
}

}  // namespace

TEST_CASE("El enemigo comienza patrullando", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    REQUIRE(std::string(enemy.currentStateName()) == "PATROLLING");
}

TEST_CASE("Un sonido fuerte hace que el enemigo comience a investigar",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    const SoundEvent event{{150.f, 100.f}, 100.f, 200.f, SoundType::Echo};
    enemy.onSound(event, Enemy::kHearingThreshold + 5.f);

    REQUIRE(std::string(enemy.currentStateName()) == "INVESTIGATING");
}

TEST_CASE("Un sonido demasiado debil es ignorado", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    const SoundEvent event{{150.f, 100.f}, 100.f, 200.f, SoundType::Footstep};
    enemy.onSound(event, Enemy::kHearingThreshold - 1.f);

    REQUIRE(std::string(enemy.currentStateName()) == "PATROLLING");
}

TEST_CASE("El enemigo persigue si el jugador esta muy cerca", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    const TileMap map = openTestMap();

    enemy.update(1.f / 60.f, enemy.position(), map);

    REQUIRE(std::string(enemy.currentStateName()) == "CHASING");
}

TEST_CASE("El enemigo deja de perseguir si el jugador se aleja demasiado",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    const TileMap map = openTestMap();

    enemy.update(1.f / 60.f, enemy.position(), map);
    REQUIRE(std::string(enemy.currentStateName()) == "CHASING");

    enemy.update(1.f / 60.f, {9000.f, 9000.f}, map);

    REQUIRE(std::string(enemy.currentStateName()) == "SEARCHING");
}

TEST_CASE("Investigar sin encontrar nada termina en buscar y luego regresar",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    const TileMap map = openTestMap();
    const sf::Vector2f farPlayer{9000.f, 9000.f};
    const float dt = 1.f / 60.f;

    const SoundEvent event{{150.f, 100.f}, 100.f, 200.f, SoundType::Echo};
    enemy.onSound(event, Enemy::kHearingThreshold + 5.f);
    REQUIRE(std::string(enemy.currentStateName()) == "INVESTIGATING");

    const float investigateDistance = 50.f;
    const int framesToInvestigate =
        static_cast<int>(investigateDistance / (Enemy::kInvestigateSpeed * dt)) + 5;
    for (int i = 0; i < framesToInvestigate; ++i) {
        enemy.update(dt, farPlayer, map);
    }
    REQUIRE(std::string(enemy.currentStateName()) == "SEARCHING");

    const int framesToDepleteSearch = static_cast<int>(Enemy::kSearchDuration / dt) + 2;
    for (int i = 0; i < framesToDepleteSearch; ++i) {
        enemy.update(dt, farPlayer, map);
    }
    REQUIRE(std::string(enemy.currentStateName()) == "RETURNING");
}