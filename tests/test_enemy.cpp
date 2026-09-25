#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "ecos/enemy/Enemy.hpp"

using namespace ecos;

namespace {

std::vector<sf::Vector2f> samplePatrolPoints() {
    return {{0.f, 0.f}, {200.f, 0.f}};
}

}  // namespace

TEST_CASE("El enemigo comienza patrullando", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    REQUIRE(std::string(enemy.currentStateName()) == "PATROLLING");
}

TEST_CASE("Un sonido fuerte hace que el enemigo comience a investigar",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    const SoundEvent event{{50.f, 0.f}, 100.f, 200.f, SoundType::Echo};
    enemy.onSound(event, Enemy::kHearingThreshold + 5.f);

    REQUIRE(std::string(enemy.currentStateName()) == "INVESTIGATING");
}

TEST_CASE("Un sonido demasiado debil es ignorado", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    const SoundEvent event{{50.f, 0.f}, 100.f, 200.f, SoundType::Footstep};
    enemy.onSound(event, Enemy::kHearingThreshold - 1.f);

    REQUIRE(std::string(enemy.currentStateName()) == "PATROLLING");
}

TEST_CASE("El enemigo persigue si el jugador esta muy cerca", "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    enemy.update(1.f / 60.f, enemy.position());  // el jugador esta justo encima

    REQUIRE(std::string(enemy.currentStateName()) == "CHASING");
}

TEST_CASE("El enemigo deja de perseguir si el jugador se aleja demasiado",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());

    enemy.update(1.f / 60.f, enemy.position());  // fuerza CHASING
    REQUIRE(std::string(enemy.currentStateName()) == "CHASING");

    enemy.update(1.f / 60.f, {5000.f, 5000.f});  // el jugador desaparece lejos

    REQUIRE(std::string(enemy.currentStateName()) == "SEARCHING");
}

TEST_CASE("Investigar sin encontrar nada termina en buscar y luego regresar",
          "[enemy][fsm]") {
    Enemy enemy(samplePatrolPoints());
    const sf::Vector2f farPlayer{9000.f, 9000.f};  // el jugador nunca esta cerca
    const float dt = 1.f / 60.f;

    const SoundEvent event{{50.f, 0.f}, 100.f, 200.f, SoundType::Echo};
    enemy.onSound(event, Enemy::kHearingThreshold + 5.f);
    REQUIRE(std::string(enemy.currentStateName()) == "INVESTIGATING");

    // Frames necesarios para recorrer los ~50px hasta el punto investigado,
    // mas un pequeño margen.
    const float investigateDistance = 50.f;
    const int framesToInvestigate =
        static_cast<int>(investigateDistance / (Enemy::kInvestigateSpeed * dt)) + 5;
    for (int i = 0; i < framesToInvestigate; ++i) {
        enemy.update(dt, farPlayer);
    }
    REQUIRE(std::string(enemy.currentStateName()) == "SEARCHING");

    // Frames necesarios para agotar el tiempo de busqueda, con un margen
    // pequeño a proposito: suficiente para que expire el temporizador,
    // pero no tanto como para que ademas de tiempo de completar el
    // regreso (eso haria que ya estuviera en PATROLLING al comprobarlo).
    const int framesToDepleteSearch = static_cast<int>(Enemy::kSearchDuration / dt) + 2;
    for (int i = 0; i < framesToDepleteSearch; ++i) {
        enemy.update(dt, farPlayer);
    }
    REQUIRE(std::string(enemy.currentStateName()) == "RETURNING");
}