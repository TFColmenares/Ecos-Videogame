#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "ecos/core/Leaderboard.hpp"
#include "ecos/world/Levels.hpp"

namespace {

struct TimesFile {
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("ecos-times-" + std::to_string(std::random_device{}()) + ".tsv");

    ~TimesFile() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

}  // namespace

TEST_CASE("La clasificacion conserva el mejor tiempo por nombre y nivel", "[leaderboard]") {
    using namespace std::chrono_literals;

    const TimesFile file;
    ecos::Leaderboard scores(file.path);
    REQUIRE(scores.timesForLevel(0).empty());
    REQUIRE(scores.record(0, U"  Jos\u00e9  Mu\u00f1oz ", 74251ms));
    REQUIRE(scores.record(0, U"JOS\u00c9 MU\u00d1OZ", 80000ms));
    REQUIRE(scores.record(0, U"jos\u00e9 mu\u00f1oz", 72123ms));
    REQUIRE(scores.record(0, U"Zara", 91000ms));
    REQUIRE(scores.record(0, U"Ana", 72123ms));
    REQUIRE(scores.record(1, U"Zara", 50000ms));

    const ecos::Leaderboard reopened(file.path);
    const auto times = reopened.timesForLevel(0);
    REQUIRE(times.size() == 3);
    CHECK(times[0].player == U"ANA");
    CHECK(times[1].player == U"JOS\u00c9 MU\u00d1OZ");
    CHECK(times[1].elapsed == 72123ms);
    CHECK(times[2].player == U"ZARA");
    const auto otherLevel = reopened.timesForLevel(1);
    REQUIRE(otherLevel.size() == 1);
    CHECK(otherLevel.front().elapsed == 50000ms);
}

TEST_CASE("La clasificacion ignora entradas invalidas", "[leaderboard]") {
    using namespace std::chrono_literals;

    const TimesFile file;
    std::ofstream(file.path) << "0\t4000\tANA\n"
                            << "00\t3000\tANA\n"
                            << "0\t-1\tANA\n"
                            << "0\t2\tA\tB\n"
                            << "900\t10\tANA\n"
                            << "0\t10\t\n"
                            << "0\t15x\tANA\n"
                            << "partial\n";
    ecos::Leaderboard scores(file.path);
    REQUIRE_FALSE(scores.record(0, U" ", 15ms));
    REQUIRE_FALSE(scores.record(ecos::levels::kLabels.size(), U"ANA", 15ms));
    REQUIRE_FALSE(scores.record(0, U"ANA", -15ms));

    const auto times = scores.timesForLevel(0);
    REQUIRE(times.size() == 1);
    CHECK(times.front().elapsed == 3000ms);
    CHECK(ecos::normalizePlayerName(U"abcdefghijklmnopqrs").empty());
    CHECK(ecos::normalizePlayerName(U" no\u00ebl ").empty());
    CHECK(ecos::normalizePlayerName(U" Luis  P\u00e9rez-2 ") == U"LUIS P\u00c9REZ-2");
    CHECK(ecos::formatLevelTime(0ms) == "00:00.000");
    CHECK(ecos::formatLevelTime(62508ms) == "01:02.508");
}
