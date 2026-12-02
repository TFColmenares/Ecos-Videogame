#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ecos/render/EchoPulse.hpp"
#include "ecos/render/FogVision.hpp"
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
TEST_CASE("El eco revela una pared al alcanzarla y luego se desvanece", "[world][echo]") {
    EchoPulse echo({96.f, 96.f});
    const sf::Vector2f nearWall{224.f, 96.f};
    const sf::Vector2f distantWall{600.f, 96.f};
    const float halfTile = TileMap::kTileSize * 0.5f;

    REQUIRE(echo.visibilityAt(nearWall, halfTile) == 0.f);
    echo.advance(0.1f);
    REQUIRE(echo.visibilityAt(nearWall, halfTile) == 0.f);
    echo.advance(0.1f);
    REQUIRE(echo.visibilityAt(nearWall, halfTile) == 1.f);

    echo.advance(1.1f);
    const float fading = echo.visibilityAt(nearWall, halfTile);
    REQUIRE(fading > 0.f);
    REQUIRE(fading < 1.f);
    REQUIRE(echo.visibilityAt(distantWall, halfTile) == 0.f);

    echo.advance(0.8f);
    REQUIRE(echo.expired());
    REQUIRE(echo.visibilityAt(nearWall, halfTile) == 0.f);
}

TEST_CASE("La criatura solo es visible con eco a cinco casillas o menos", "[world][echo][fog]") {
    const sf::Vector2f player{160.f, 160.f};
    const sf::Vector2f onLimit = player + sf::Vector2f{5.f * TileMap::kTileSize, 0.f};
    const sf::Vector2f beyondLimit = onLimit + sf::Vector2f{1.f, 0.f};
    std::vector<EchoPulse> echoes;
    REQUIRE(creatureEchoVisibility(player, player, echoes) == 0.f);

    echoes.emplace_back(player);
    echoes.front().advance(0.3f);
    REQUIRE(creatureEchoVisibility(player, onLimit, echoes) == 0.f);
    echoes.front().advance(0.3f);
    REQUIRE(creatureEchoVisibility(player, onLimit, echoes) == 1.f);
    REQUIRE(strongestEchoAt(echoes, beyondLimit) == 1.f);
    REQUIRE(creatureEchoVisibility(player, beyondLimit, echoes) == 0.f);

    echoes.front().advance(1.5f);
    REQUIRE(creatureEchoVisibility(player, onLimit, echoes) == 0.f);
}

TEST_CASE("El eco alcanza la pared a seis casillas y no mas alla", "[world][echo]") {
    const sf::Vector2f origin{96.f, 96.f};
    const float sixTiles = 6.f * TileMap::kTileSize;
    const float halfTile = TileMap::kTileSize * 0.5f;
    EchoPulse echo(origin);
    echo.advance(0.6f);

    REQUIRE(echo.waveRadius() == sixTiles);
    const auto onBoundary = origin + sf::Vector2f{sixTiles + halfTile, 0.f};
    REQUIRE(echo.visibilityAt(onBoundary, halfTile) == 1.f);
    REQUIRE(echo.visibilityAt(onBoundary + sf::Vector2f{1.f, 0.f}, halfTile) == 0.f);
}
