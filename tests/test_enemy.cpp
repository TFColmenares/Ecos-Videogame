#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/SearchState.hpp"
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

    const auto advanceUntilStateChanges = [&](const std::string& state, int frameLimit) {
        for (int i = 0; i < frameLimit && enemy.currentStateName() == state; ++i) {
            enemy.update(dt, farPlayer, map);
        }
    };

    advanceUntilStateChanges("INVESTIGATING", 60);
    REQUIRE(std::string(enemy.currentStateName()) == "SEARCHING");

    advanceUntilStateChanges("SEARCHING", static_cast<int>(Enemy::kSearchDuration / dt) + 2);
    REQUIRE(std::string(enemy.currentStateName()) == "RETURNING");

    advanceUntilStateChanges("RETURNING", 180);
    REQUIRE(std::string(enemy.currentStateName()) == "PATROLLING");
}

TEST_CASE("La fase de busqueda avanza hacia la ultima posicion conocida",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    const TileMap map = openTestMap();
    const sf::Vector2f before = enemy.position();
    const sf::Vector2f target{250.f, 150.f};

    SearchState search(target);
    search.enter(enemy);

    const float dt = 1.f / 60.f;
    for (int i = 0; i < 60; ++i) {
        search.update(enemy, dt, {9000.f, 9000.f}, map);
    }

    REQUIRE(enemy.position() != before);
}
TEST_CASE("El enemigo recalcula su ruta cuando cambia una puerta", "[enemy][door]") {
    TileMap map;
    REQUIRE(map.loadFromString("#####\n#.1.#\n#####\n"));
    const sf::Vector2f start{96.f, 96.f};
    const sf::Vector2f target{236.f, 96.f};
    Enemy enemy({start});
    const float dt = 1.f / 60.f;

    REQUIRE_FALSE(enemy.moveToward(target, Enemy::kPatrolSpeed, dt, map));
    REQUIRE(enemy.position() == start);

    map.setDoorOpen('1', true);
    REQUIRE_FALSE(enemy.moveToward(target, Enemy::kPatrolSpeed, dt, map));
    REQUIRE(enemy.position().x > start.x);

    map.setDoorOpen('1', false);
    const sf::Vector2f beforeClosing = enemy.position();
    REQUIRE_FALSE(enemy.moveToward(target, Enemy::kPatrolSpeed, dt, map));
    REQUIRE(enemy.position() == beforeClosing);

    map.setDoorOpen('1', true);
    bool arrived = false;
    for (int i = 0; i < 180 && !arrived; ++i) {
        arrived = enemy.moveToward(target, Enemy::kPatrolSpeed, dt, map);
    }
    REQUIRE(arrived);
    REQUIRE(enemy.position().x > 230.f);
}

TEST_CASE("La persecucion alcanza al jugador dentro de una misma celda", "[enemy][fsm]") {
    const TileMap map = openTestMap();
    Enemy enemy({{84.f, 96.f}});
    const sf::Vector2f player{118.f, 96.f};
    for (int i = 0; i < 30; ++i) {
        enemy.update(1.f / 60.f, player, map);
    }
    REQUIRE(std::string(enemy.currentStateName()) == "CHASING");
    REQUIRE(enemy.position().x >= player.x - Enemy::kArriveEpsilon);
}
