#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ecos {

inline constexpr std::size_t kMaxPlayerNameLength = 18;
inline constexpr std::size_t kTimesPerPage = 6;

char32_t playerNameCharacter(char32_t character);
std::u32string normalizePlayerName(std::u32string_view name);
std::string formatLevelTime(std::chrono::milliseconds time);

struct LevelTime {
    std::u32string player;
    std::chrono::milliseconds elapsed;
};

class Leaderboard {
public:
    explicit Leaderboard(std::filesystem::path path);

    void reload();
    bool record(std::size_t level, std::u32string_view player, std::chrono::milliseconds elapsed);
    std::vector<LevelTime> timesForLevel(std::size_t level) const;

private:
    struct Entry {
        std::size_t level;
        LevelTime time;
    };

    std::filesystem::path m_path;
    std::vector<Entry> m_entries;
};

}  // namespace ecos
