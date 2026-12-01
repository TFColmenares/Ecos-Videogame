#include <catch2/catch_test_macros.hpp>

#include "ecos/enemy/Pathfinder.hpp"
#include "ecos/world/TileMap.hpp"

using namespace ecos;

TEST_CASE("En un pasillo abierto, A* encuentra un camino directo",
          "[enemy][pathfinding]") {
    TileMap map;
    map.loadFromString(
        "########\n"
        "#......#\n"
        "########\n");

    const auto path = Pathfinder::findPath(map, {80.f, 80.f}, {400.f, 80.f});

    REQUIRE(path.has_value());
    REQUIRE_FALSE(path->empty());
}

TEST_CASE("A* rodea una pared en vez de fallar", "[enemy][pathfinding]") {
    TileMap map;
    // Pared central con abertura en la fila de abajo: para ir de un
    // lado al otro hay que bajar, cruzar por la abertura, y volver a
    // subir -no hay linea recta posible.
    map.loadFromString(
        "#########\n"
        "#...#...#\n"
        "#...#...#\n"
        "#.......#\n"
        "#########\n");

    const auto path = Pathfinder::findPath(map, {80.f, 80.f}, {450.f, 80.f});

    REQUIRE(path.has_value());

    // El camino debe existir y no ser trivialmente corto: si de verdad
    // rodeo la pared en vez de "atravesarla", tiene varios pasos.
    REQUIRE(path->size() > 2);
}

TEST_CASE("Sin ningun camino posible, A* devuelve nullopt", "[enemy][pathfinding]") {
    TileMap map;
    map.loadFromString(
        "#########\n"
        "#...#...#\n"
        "#...#...#\n"
        "#...#...#\n"
        "#########\n");
    // Sin ninguna abertura en la pared central: las dos mitades quedan
    // completamente aisladas.

    const auto path = Pathfinder::findPath(map, {80.f, 80.f}, {450.f, 80.f});

    REQUIRE_FALSE(path.has_value());
}

TEST_CASE("El origen y el destino en la misma celda dan un camino vacio",
          "[enemy][pathfinding]") {
    TileMap map;
    map.loadFromString(
        "#####\n"
        "#...#\n"
        "#####\n");

    const auto path = Pathfinder::findPath(map, {100.f, 80.f}, {110.f, 85.f});

    REQUIRE(path.has_value());
    REQUIRE(path->empty());
}