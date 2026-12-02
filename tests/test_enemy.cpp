#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "ecos/audio/SoundSystem.hpp"
#include "ecos/enemy/Enemy.hpp"
#include "ecos/enemy/Pathfinder.hpp"
#include "ecos/enemy/SearchState.hpp"
#include "ecos/entity/Player.hpp"
#include "ecos/world/ArchiveLevel.hpp"
#include "ecos/world/Levels.hpp"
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

TEST_CASE("Subestacion aumenta el oido, la velocidad de persecucion y el tiempo de busqueda",
          "[enemy][levels]") {
    const TileMap map = openTestMap();
    const sf::Vector2f spawn{160.f, 160.f};
    const auto behavior = levels::definition(2).enemy;
    Enemy normal({spawn});
    Enemy aggressive({spawn}, behavior);

    SoundSystem sound;
    sound.setTileMap(&map);
    sound.subscribe(&normal);
    sound.subscribe(&aggressive);
    sound.emit({288.f, 160.f}, 25.f, 140.f, SoundType::Footstep);
    REQUIRE(std::string(normal.currentStateName()) == "PATROLLING");
    REQUIRE(std::string(aggressive.currentStateName()) == "INVESTIGATING");

    const float dt = 1.f / 60.f;
    const sf::Vector2f atDistance{228.f, 160.f};
    normal.update(dt, atDistance, map);
    aggressive.update(dt, atDistance, map);
    REQUIRE_FALSE(normal.isChasing());
    REQUIRE(aggressive.isChasing());

    normal = Enemy({spawn});
    aggressive = Enemy({spawn}, behavior);
    const sf::Vector2f nearby{193.f, 160.f};
    normal.update(dt, nearby, map);
    aggressive.update(dt, nearby, map);
    REQUIRE(normal.isChasing());
    REQUIRE(aggressive.isChasing());
    REQUIRE(aggressive.position().x > normal.position().x);

    SearchState shortSearch(spawn);
    SearchState longerSearch(spawn);
    shortSearch.enter(normal);
    longerSearch.enter(aggressive);
    const sf::Vector2f farAway{9000.f, 9000.f};
    bool normalFinished = false;
    for (int tick = 0; tick < 300; ++tick) {
        if (!normalFinished) {
            normalFinished = static_cast<bool>(shortSearch.update(normal, dt, farAway, map));
        }
        REQUIRE_FALSE(longerSearch.update(aggressive, dt, farAway, map));
    }
    REQUIRE(normalFinished);
}

TEST_CASE("Desde Bodega aumenta la presion de las criaturas en cada nivel",
          "[enemy][levels]") {
    const TileMap map = openTestMap();
    const sf::Vector2f spawn{160.f, 160.f};
    constexpr float dt = 1.f / 60.f;

    for (std::size_t index = 3; index < levels::kLabels.size(); ++index) {
        CAPTURE(index + 1);
        const auto& previous = levels::definition(index - 1).enemy;
        const auto& behavior = levels::definition(index).enemy;
        CHECK(behavior.patrolSpeed > previous.patrolSpeed);
        CHECK(behavior.investigateSpeed > previous.investigateSpeed);
        CHECK(behavior.chaseSpeed > previous.chaseSpeed);
        CHECK(behavior.hearingThreshold < previous.hearingThreshold);
        CHECK(behavior.catchRadius > previous.catchRadius);
        CHECK(behavior.loseChaseDistance > previous.loseChaseDistance);
        CHECK(behavior.searchDuration > previous.searchDuration);
        CHECK(behavior.searchRadiusScale > previous.searchRadiusScale);

        Enemy earlier({spawn}, previous);
        Enemy current({spawn}, behavior);
        const float detectionDistance = (previous.catchRadius + behavior.catchRadius) * 0.5f;
        const auto nearby = spawn + sf::Vector2f{detectionDistance, 0.f};
        earlier.update(dt, nearby, map);
        current.update(dt, nearby, map);
        CHECK_FALSE(earlier.isChasing());
        CHECK(current.isChasing());

        const SoundEvent footstep{nearby, 25.f, 140.f, SoundType::Footstep};
        const float faintSound = (previous.hearingThreshold + behavior.hearingThreshold) * 0.5f;
        earlier = Enemy({spawn}, previous);
        current = Enemy({spawn}, behavior);
        earlier.onSound(footstep, faintSound);
        current.onSound(footstep, faintSound);
        CHECK(std::string(earlier.currentStateName()) == "PATROLLING");
        CHECK(std::string(current.currentStateName()) == "INVESTIGATING");
    }
}

TEST_CASE("El jugador puede abrir distancia corriendo desde Bodega hasta Nexo",
          "[enemy][levels]") {
    const TileMap map = openTestMap();
    const sf::Vector2f enemySpawn{160.f, 160.f};
    const sf::Vector2f playerSpawn{224.f, 160.f};
    constexpr float dt = 1.f / 60.f;

    for (std::size_t index = 3; index < levels::kLabels.size(); ++index) {
        CAPTURE(index + 1);
        Enemy enemy({enemySpawn}, levels::definition(index).enemy);
        Player player(playerSpawn);
        enemy.update(dt, player.position(), map);
        REQUIRE(enemy.isChasing());
        const float initialGap = player.position().x - enemy.position().x;
        player.setMovementInput({1.f, 0.f}, MovementMode::Running);
        for (int step = 0; step < 180; ++step) {
            player.update(dt, map);
            enemy.update(dt, player.position(), map);
        }
        CHECK(player.position().x - enemy.position().x > initialGap);
    }
}

TEST_CASE("Las trampas ocultas estan en terreno alcanzable para la criatura",
          "[enemy][levels][trap]") {
    for (std::size_t index = 0; index < levels::kLabels.size(); ++index) {
        const auto& level = levels::definition(index);
        auto map = levels::loadMap(level);
        if (index == levels::kNexoIndex) map.setDoorOpen(level.keyDoor, true);
        REQUIRE_FALSE(level.patrols.empty());
        for (const auto tile : level.traps) {
            CAPTURE(index, tile.x, tile.y);
            REQUIRE_FALSE(map.isWallAt(tile.x, tile.y));
            const sf::Vector2f position{(tile.x + 0.5f) * TileMap::kTileSize,
                                        (tile.y + 0.5f) * TileMap::kTileSize};
            REQUIRE(Pathfinder::findPath(map, level.patrols.front().front(), position));
        }
    }
}


TEST_CASE("Sala de prueba ensena la llave y los botones en orden", "[world][tutorial]") {
    const auto& level = levels::definition(0);
    auto map = levels::loadMap(level);
    const auto start = archive::tileCenter(level.spawn);
    const auto key = archive::tileCenter(level.key);
    const auto exit = archive::tileCenter({23, 13});
    const auto firstButton = archive::tileCenter(level.switches.front());

    REQUIRE(map.isExitAt(exit));
    REQUIRE(level.keyDoor != level.puzzleDoor);
    REQUIRE(Pathfinder::findPath(map, start, key));
    REQUIRE_FALSE(Pathfinder::findPath(map, start, firstButton));

    map.setDoorOpen(level.keyDoor, true);
    REQUIRE(Pathfinder::findPath(map, key, firstButton));
    for (const auto button : level.switches) {
        REQUIRE(Pathfinder::findPath(map, firstButton, archive::tileCenter(button)));
    }
    REQUIRE_FALSE(Pathfinder::findPath(map, firstButton, exit));
    map.setDoorOpen(level.puzzleDoor, true);
    REQUIRE(Pathfinder::findPath(map, firstButton, exit));
}


TEST_CASE("Los seis niveles nuevos tienen patrullas multiples y una ruta a la salida",
          "[world][levels]") {
    REQUIRE(levels::kLabels.size() == 9);
    for (std::size_t index = 3; index < levels::kLabels.size(); ++index) {
        CAPTURE(index);
        const auto& level = levels::definition(index);
        auto map = levels::loadMap(level);
        const auto start = archive::tileCenter(level.spawn);
        const auto key = archive::tileCenter(level.key);
        const auto firstSwitch = archive::tileCenter(level.switches.front());
        sf::Vector2f exit{};
        int exits = 0;
        for (int y = 0; y < map.height(); ++y) {
            for (int x = 0; x < map.width(); ++x) {
                const auto cell = archive::tileCenter({x, y});
                if (map.isExitAt(cell)) {
                    exit = cell;
                    ++exits;
                }
            }
        }
        REQUIRE(exits == 1);
        REQUIRE(level.patrols.size() == (index < 6 ? 2 : 3));
        for (const auto& patrol : level.patrols) {
            REQUIRE(patrol.size() >= 2);
            for (std::size_t stop = 0; stop < patrol.size(); ++stop) {
                REQUIRE(Pathfinder::findPath(map, patrol[stop], patrol[(stop + 1) % patrol.size()]));
            }
            for (const auto trap : level.traps) {
                auto trapMap = map;
                if (index == levels::kNexoIndex) trapMap.setDoorOpen(level.keyDoor, true);
                REQUIRE(Pathfinder::findPath(trapMap, patrol.front(), archive::tileCenter(trap)));
            }
        }

        REQUIRE(Pathfinder::findPath(map, start, key));
        REQUIRE_FALSE(Pathfinder::findPath(map, start, firstSwitch));
        map.setDoorOpen(level.keyDoor, true);
        auto position = key;
        for (const auto button : level.switches) {
            const auto target = archive::tileCenter(button);
            REQUIRE(Pathfinder::findPath(map, position, target));
            position = target;
        }
        REQUIRE_FALSE(Pathfinder::findPath(map, position, exit));
        map.setDoorOpen(level.puzzleDoor, true);
        REQUIRE(Pathfinder::findPath(map, position, exit));
    }
}


TEST_CASE("Nexo cambia sus muros y objetivos sin bloquear el recorrido", "[world][nexo]") {
    const auto& level = levels::definition(levels::kNexoIndex);
    std::mt19937 random(81);
    auto layout = levels::makeNexoLayout(random);
    const auto other = levels::makeNexoLayout(random);
    REQUIRE(layout.switches.size() == 5);
    REQUIRE((layout.key != other.key || layout.switches != other.switches));
    auto map = levels::loadMap(level);
    const sf::Vector2i safeTile{8, 2};
    constexpr sf::Vector2f boxSize{36.f, 36.f};
    const std::vector<sf::FloatRect> occupied{
        {archive::tileCenter(safeTile) - boxSize * 0.5f, boxSize}
    };
    const auto exit = archive::tileCenter(levels::kNexoExit);
    REQUIRE(map.isExitAt(exit));

    for (int shift = 0; shift < 10; ++shift) {
        const auto previous = layout.movingWalls;
        const auto revision = map.navigationRevision();
        levels::shiftNexoWalls(map, layout, occupied, random);
        REQUIRE(layout.movingWalls.size() == 20);
        REQUIRE(layout.movingWalls != previous);
        REQUIRE(map.navigationRevision() > revision);
        REQUIRE_FALSE(map.isWallAt(safeTile.x, safeTile.y));
        REQUIRE(map.isWallAt(6, 7));
        REQUIRE(map.isExitAt(exit));

        auto routeMap = map;
        const auto key = archive::tileCenter(layout.key);
        REQUIRE(Pathfinder::findPath(routeMap, archive::tileCenter(level.spawn), key));
        REQUIRE_FALSE(Pathfinder::findPath(routeMap, key, archive::tileCenter(layout.switches.front())));
        routeMap.setDoorOpen(level.keyDoor, true);
        auto position = key;
        for (const auto button : layout.switches) {
            REQUIRE(button.y > 15);
            REQUIRE(button.y < 23);
            const auto target = archive::tileCenter(button);
            REQUIRE(Pathfinder::findPath(routeMap, position, target));
            position = target;
        }
        REQUIRE_FALSE(Pathfinder::findPath(routeMap, position, exit));
        routeMap.setDoorOpen(level.puzzleDoor, true);
        REQUIRE(Pathfinder::findPath(routeMap, position, exit));
    }
}
