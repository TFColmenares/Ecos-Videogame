#include <catch2/catch_test_macros.hpp>

#include "ecos/core/Version.hpp"

TEST_CASE("La version del juego no esta vacia", "[core]") {
    REQUIRE_FALSE(ecos::gameVersion().empty());
}

TEST_CASE("La version tiene formato mayor.menor.parche", "[core]") {
    const auto v = ecos::gameVersion();
    const auto first = v.find('.');
    const auto second = v.find('.', first + 1);
    REQUIRE(first != std::string_view::npos);
    REQUIRE(second != std::string_view::npos);
}