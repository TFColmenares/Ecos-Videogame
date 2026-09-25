#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ecos/core/Time.hpp"

TEST_CASE("El paso fijo produce 60 actualizaciones por segundo", "[core][time]") {
    const float stepsPerSecond = 1.f / ecos::kFixedTimeStep;
    REQUIRE(stepsPerSecond == Catch::Approx(60.f));
}

TEST_CASE("El tiempo maximo de frame es mayor que el paso fijo", "[core][time]") {
    // Si no lo fuera, el acumulador nunca podria "ponerse al dia" bien.
    REQUIRE(ecos::kMaxFrameTime > ecos::kFixedTimeStep);
}