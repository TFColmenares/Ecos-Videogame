#include <catch2/catch_test_macros.hpp>

#include "ecos/entity/Player.hpp"
#include "ecos/interaction/Key.hpp"
#include "ecos/interaction/Switch.hpp"
#include "ecos/puzzle/PuzzleController.hpp"
#include "ecos/world/TileMap.hpp"

using namespace ecos;

namespace {

TileMap mapWithDoorAndExit() {
    TileMap map;
    map.loadFromString(
        "########\n"
        "#..1...#\n"
        "#......#\n"
        "#.....X#\n"
        "########\n");
    return map;
}

}  // namespace

TEST_CASE("Una puerta empieza cerrada y bloquea el paso", "[world][tilemap][door]") {
    TileMap map = mapWithDoorAndExit();
    REQUIRE(map.isWallAt(3, 1));
    REQUIRE_FALSE(map.isDoorOpen('1'));
}

TEST_CASE("Abrir una puerta deja de bloquear esa celda", "[world][tilemap][door]") {
    TileMap map = mapWithDoorAndExit();
    map.setDoorOpen('1', true);

    REQUIRE(map.isDoorOpen('1'));
    REQUIRE_FALSE(map.isWallAt(3, 1));
}

TEST_CASE("isExitAt detecta la casilla de salida marcada con X",
          "[world][tilemap][exit]") {
    TileMap map = mapWithDoorAndExit();
    REQUIRE(map.isExitAt({6.5f * TileMap::kTileSize, 3.5f * TileMap::kTileSize}));
    REQUIRE_FALSE(map.isExitAt({1.5f * TileMap::kTileSize, 1.5f * TileMap::kTileSize}));
}

TEST_CASE("Recoger una llave abre su puerta y se registra en el jugador",
          "[interaction][key]") {
    TileMap map = mapWithDoorAndExit();
    Player player;
    Key key({100.f, 100.f}, '1');

    REQUIRE(key.isActive());
    key.onInteract(player, map);

    REQUIRE_FALSE(key.isActive());
    REQUIRE(player.hasKey('1'));
    REQUIRE(map.isDoorOpen('1'));
}

TEST_CASE("Presionar los interruptores en el orden correcto abre la puerta",
          "[interaction][puzzle]") {
    TileMap map = mapWithDoorAndExit();
    Player player;
    PuzzleController puzzle({0, 1, 2}, '1');

    Switch a({0.f, 0.f}, 0, &puzzle);
    Switch b({0.f, 0.f}, 1, &puzzle);
    Switch c({0.f, 0.f}, 2, &puzzle);
    puzzle.registerSwitch(&a);
    puzzle.registerSwitch(&b);
    puzzle.registerSwitch(&c);

    a.onInteract(player, map);
    b.onInteract(player, map);
    c.onInteract(player, map);

    REQUIRE(puzzle.isSolved());
    REQUIRE(map.isDoorOpen('1'));
}

TEST_CASE("Un orden incorrecto reinicia el progreso del puzzle",
          "[interaction][puzzle]") {
    TileMap map = mapWithDoorAndExit();
    Player player;
    PuzzleController puzzle({0, 1, 2}, '1');

    Switch a({0.f, 0.f}, 0, &puzzle);
    Switch b({0.f, 0.f}, 1, &puzzle);
    Switch c({0.f, 0.f}, 2, &puzzle);
    puzzle.registerSwitch(&a);
    puzzle.registerSwitch(&b);
    puzzle.registerSwitch(&c);

    a.onInteract(player, map);
    c.onInteract(player, map);  // orden incorrecto: reinicia
    a.onInteract(player, map);
    b.onInteract(player, map);
    c.onInteract(player, map);

    REQUIRE(puzzle.isSolved());
}