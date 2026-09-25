#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ecos/world/TileMap.hpp"

using namespace ecos;

TEST_CASE("Un mapa valido se carga con las dimensiones correctas", "[world][tilemap]") {
    TileMap map;
    const bool loaded = map.loadFromString(
        "#####\n"
        "#...#\n"
        "#####\n");

    REQUIRE(loaded);
    REQUIRE(map.width() == 5);
    REQUIRE(map.height() == 3);
}

TEST_CASE("Filas de distinto largo hacen fallar la carga", "[world][tilemap]") {
    TileMap map;
    const bool loaded = map.loadFromString(
        "#####\n"
        "#...\n"
        "#####\n");

    REQUIRE_FALSE(loaded);
}

TEST_CASE("Las celdas se identifican correctamente como pared o piso",
          "[world][tilemap]") {
    TileMap map;
    map.loadFromString(
        "#####\n"
        "#...#\n"
        "#####\n");

    REQUIRE(map.isWallAt(0, 0));
    REQUIRE_FALSE(map.isWallAt(2, 1));
    REQUIRE(map.isWallAt(-1, 1));
    REQUIRE(map.isWallAt(99, 1));
}

TEST_CASE("Un rectangulo que cae sobre una pared queda bloqueado",
          "[world][tilemap]") {
    TileMap map;
    map.loadFromString(
        "#####\n"
        "#...#\n"
        "#####\n");

    const sf::FloatRect onFloor({80.f, 70.f}, {20.f, 20.f});
    const sf::FloatRect onWall({0.f, 0.f}, {20.f, 20.f});

    REQUIRE_FALSE(map.isRectBlocked(onFloor));
    REQUIRE(map.isRectBlocked(onWall));
}

TEST_CASE("La distancia sonora en un pasillo abierto es cercana a la linea recta",
          "[world][tilemap]") {
    TileMap map;
    map.loadFromString(
        "##########\n"
        "#........#\n"
        "##########\n");

    const float distance = map.soundDistance({80.f, 80.f}, {560.f, 80.f});
    REQUIRE(distance == Catch::Approx(480.f).margin(TileMap::kTileSize));
}

TEST_CASE("Una pared entre el sonido y el listener aumenta la distancia sonora",
          "[world][tilemap]") {
    TileMap mapWithWall;
    mapWithWall.loadFromString(
        "#########\n"
        "#...#...#\n"
        "#...#...#\n"
        "#...#...#\n"
        "#########\n");

    TileMap mapWithoutWall;
    mapWithoutWall.loadFromString(
        "#########\n"
        "#.......#\n"
        "#.......#\n"
        "#.......#\n"
        "#########\n");

    const sf::Vector2f from{100.f, 100.f};
    const sf::Vector2f to{450.f, 100.f};

    const float distanceWithWall = mapWithWall.soundDistance(from, to);
    const float distanceWithoutWall = mapWithoutWall.soundDistance(from, to);

    REQUIRE(distanceWithWall > distanceWithoutWall);
}