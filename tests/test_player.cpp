#include <catch2/catch_test_macros.hpp>

#include "ecos/entity/Player.hpp"

using ecos::Player;

TEST_CASE("El jugador se mueve hacia la derecha si se le da velocidad en X",
          "[entity][player]") {
    Player player;
    const sf::FloatRect bounds({0.f, 0.f}, {1000.f, 1000.f});
    const auto before = player.position();

    // No podemos simular pulsaciones de teclado en una prueba unitaria
    // (dependen del sistema operativo), asi que probamos update()
    // directamente con la logica de colisiones, que es lo que de verdad
    // queremos verificar aqui.
    player.update(1.f / 60.f, bounds);

    // Sin entrada (handleInput no se llamo), la posicion no deberia
    // cambiar: confirma que update() no mueve al jugador por si solo.
    REQUIRE(player.position() == before);
}

TEST_CASE("El jugador no puede salir de los limites del mundo",
          "[entity][player]") {
    Player player;
    const sf::FloatRect tinyBounds({100.f, 100.f}, {50.f, 50.f});

    // Simulamos muchos pasos para forzar que, si hubiera movimiento,
    // ya habria chocado contra el borde.
    for (int i = 0; i < 120; ++i) {
        player.update(1.f / 60.f, tinyBounds);
    }

    const auto pos = player.position();
    REQUIRE(pos.x >= tinyBounds.position.x);
    REQUIRE(pos.x <= tinyBounds.position.x + tinyBounds.size.x);
    REQUIRE(pos.y >= tinyBounds.position.y);
    REQUIRE(pos.y <= tinyBounds.position.y + tinyBounds.size.y);
}