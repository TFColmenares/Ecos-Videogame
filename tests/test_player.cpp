#include <catch2/catch_approx.hpp>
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

TEST_CASE("El jugador corre mas rapido y mantiene la velocidad en diagonal", "[entity][player]") {
    using ecos::MovementMode;
    const auto map = smallRoom();
    const sf::Vector2f spawn{160.f, 160.f};
    constexpr float dt = 1.f / 60.f;
    Player player(spawn);

    player.setMovementInput({1.f, 0.f}, MovementMode::Walking);
    player.update(dt, map);
    const float walkDistance = (player.position() - spawn).length();

    player = Player(spawn);
    player.setMovementInput({1.f, 0.f}, MovementMode::Running);
    player.update(dt, map);
    const float runDistance = (player.position() - spawn).length();
    REQUIRE(runDistance > walkDistance);

    player = Player(spawn);
    player.setMovementInput({1.f, 1.f}, MovementMode::Running);
    player.update(dt, map);
    REQUIRE((player.position() - spawn).length() == Catch::Approx(runDistance).margin(0.001f));

    const auto stop = player.position();
    player.setMovementInput({}, MovementMode::Running);
    player.update(dt, map);
    REQUIRE(player.position() == stop);
}
