#include <catch2/catch_test_macros.hpp>

#include "ecos/entity/Player.hpp"
#include "ecos/world/TileMap.hpp"

using ecos::Player;
using ecos::TileMap;

namespace {

TileMap smallRoom() {
    TileMap map;
    map.loadFromString(
        "#####\n"
        "#...#\n"
        "#...#\n"
        "#...#\n"
        "#####\n");
    return map;
}

}  // namespace

TEST_CASE("El jugador no se mueve si no hay entrada de teclado",
          "[entity][player]") {
    Player player;
    const TileMap map = smallRoom();
    const auto before = player.position();

    // No podemos simular pulsaciones de teclado en una prueba unitaria,
    // asi que probamos update() sin haber llamado a handleInput(): la
    // direccion de entrada queda en (0,0) y no deberia haber movimiento.
    player.update(1.f / 60.f, map);

    REQUIRE(player.position() == before);
}

TEST_CASE("El jugador permanece dentro de los limites del mapa",
          "[entity][player]") {
    Player player;
    const TileMap map = smallRoom();

    for (int i = 0; i < 120; ++i) {
        player.update(1.f / 60.f, map);
    }

    const auto pos = player.position();
    const float mapWidth = static_cast<float>(map.width()) * TileMap::kTileSize;
    const float mapHeight = static_cast<float>(map.height()) * TileMap::kTileSize;

    REQUIRE(pos.x >= 0.f);
    REQUIRE(pos.x <= mapWidth);
    REQUIRE(pos.y >= 0.f);
    REQUIRE(pos.y <= mapHeight);
}