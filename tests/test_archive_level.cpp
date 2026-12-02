#include <catch2/catch_test_macros.hpp>

#include "ecos/core/Time.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/Pathfinder.hpp"
#include "ecos/entity/Player.hpp"
#include "ecos/interaction/Key.hpp"
#include "ecos/interaction/Switch.hpp"
#include "ecos/puzzle/PuzzleController.hpp"
#include "ecos/world/ArchiveLevel.hpp"

using namespace ecos;

TEST_CASE("El archivo exige la llave y la secuencia para llegar a la salida", "[world][archive]") {
    TileMap map = archive::loadMap();
    const auto spawn = archive::tileCenter(archive::kSpawn);
    const auto keyPosition = archive::tileCenter(archive::kKey);
    const auto exit = archive::tileCenter(archive::kExit);
    const auto switches = archive::kSwitches;
    const auto first = archive::tileCenter(switches[0]);
    const auto second = archive::tileCenter(switches[1]);
    const auto third = archive::tileCenter(switches[2]);

    REQUIRE(map.isExitAt(exit));
    REQUIRE(Pathfinder::findPath(map, spawn, keyPosition));
    REQUIRE_FALSE(Pathfinder::findPath(map, spawn, first));

    map.setDoorOpen(archive::kPuzzleDoor, true);
    REQUIRE_FALSE(Pathfinder::findPath(map, spawn, exit));
    map.setDoorOpen(archive::kPuzzleDoor, false);

    Player player(spawn);
    Key key(keyPosition, archive::kKeyDoor);
    key.onInteract(player, map);
    REQUIRE(player.hasKey(archive::kKeyDoor));
    REQUIRE(Pathfinder::findPath(map, keyPosition, first));
    REQUIRE_FALSE(Pathfinder::findPath(map, spawn, exit));

    PuzzleController puzzle({0, 1, 2}, archive::kPuzzleDoor);
    Switch a(first, 0, &puzzle);
    Switch b(second, 1, &puzzle);
    Switch c(third, 2, &puzzle);
    puzzle.registerSwitch(&a);
    puzzle.registerSwitch(&b);
    puzzle.registerSwitch(&c);

    REQUIRE(Pathfinder::findPath(map, first, second));
    REQUIRE(Pathfinder::findPath(map, second, third));

    a.onInteract(player, map);
    c.onInteract(player, map);
    REQUIRE_FALSE(map.isDoorOpen(archive::kPuzzleDoor));
    a.onInteract(player, map);
    b.onInteract(player, map);
    c.onInteract(player, map);

    REQUIRE(puzzle.isSolved());
    REQUIRE(Pathfinder::findPath(map, third, exit));
}

TEST_CASE("La criatura completa su ronda con ambas puertas cerradas", "[enemy][archive]") {
    const TileMap map = archive::loadMap();
    const auto patrol = archive::patrolPoints();
    Enemy enemy(patrol);
    const auto safeSpawn = archive::tileCenter(archive::kSpawn);

    REQUIRE_FALSE(Pathfinder::findPath(map, enemy.position(), safeSpawn));
    for (std::size_t stop = 0; stop < patrol.size(); ++stop) {
        REQUIRE(enemy.patrolIndex() == stop);
        for (int tick = 0; tick < 1800 && enemy.patrolIndex() == stop; ++tick) {
            enemy.update(kFixedTimeStep, safeSpawn, map);
        }
        REQUIRE(enemy.patrolIndex() == (stop + 1) % patrol.size());
        REQUIRE(map.worldToTile(enemy.position()) == map.worldToTile(patrol[stop]));
    }
}
