#include "ecos/core/Leaderboard.hpp"

#include <SFML/System/String.hpp>

#include <algorithm>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

#include "ecos/world/Levels.hpp"

namespace ecos {
namespace {

template <typename Integer>
bool readNumber(std::string_view text, Integer& value) {
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

auto matchPlayer(std::size_t level, std::u32string_view player) {
    return [level, player](const auto& entry) {
        return entry.level == level && entry.time.player == player;
    };
}

}  // namespace

char32_t playerNameCharacter(char32_t character) {
    if (character >= U'a' && character <= U'z') return character - U'a' + U'A';
    constexpr std::u32string_view lower = U"\u00e1\u00e9\u00ed\u00f3\u00fa\u00fc\u00f1";
    constexpr std::u32string_view upper = U"\u00c1\u00c9\u00cd\u00d3\u00da\u00dc\u00d1";
    const auto index = lower.find(character);
    if (index != lower.npos) return upper[index];

    if ((character >= U'A' && character <= U'Z') ||
        (character >= U'0' && character <= U'9') ||
        upper.find(character) != upper.npos || character == U' ' || character == U'-') {
        return character;
    }
    return U'\0';
}

std::u32string normalizePlayerName(std::u32string_view name) {
    std::u32string normalized;
    for (const auto character : name) {
        const auto display = playerNameCharacter(character);
        if (display == U'\0') return {};
        if (display == U' ' && (normalized.empty() || normalized.back() == U' ')) continue;
        normalized.push_back(display);
    }
    if (!normalized.empty() && normalized.back() == U' ') normalized.pop_back();
    if (normalized.size() > kMaxPlayerNameLength) return {};
    return normalized;
}

std::string formatLevelTime(std::chrono::milliseconds time) {
    const auto elapsed = time.count();
    std::ostringstream formatted;
    formatted << std::setfill('0') << std::setw(2) << elapsed / 60000 << ':'
              << std::setw(2) << elapsed / 1000 % 60 << '.'
              << std::setw(3) << elapsed % 1000;
    return formatted.str();
}

Leaderboard::Leaderboard(std::filesystem::path path) : m_path(std::move(path)) {
    reload();
}

void Leaderboard::reload() {
    m_entries.clear();
    std::ifstream file(m_path);
    for (std::string line; std::getline(file, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto first = line.find('\t');
        if (first == std::string::npos) continue;
        const auto second = line.find('\t', first + 1);
        if (second == std::string::npos) continue;

        const std::string_view values{line};
        std::size_t level = 0;
        std::chrono::milliseconds::rep milliseconds = 0;
        if (!readNumber(values.substr(0, first), level) || level >= levels::kLabels.size() ||
            !readNumber(values.substr(first + 1, second - first - 1), milliseconds) ||
            milliseconds < 0) {
            continue;
        }

        const auto name = values.substr(second + 1);
        auto player = normalizePlayerName(sf::String::fromUtf8(name.begin(), name.end()).toUtf32());
        if (player.empty()) continue;

        const auto elapsed = std::chrono::milliseconds{milliseconds};
        const auto previous = std::find_if(m_entries.begin(), m_entries.end(),
                                           matchPlayer(level, player));
        if (previous == m_entries.end()) {
            m_entries.push_back({level, {std::move(player), elapsed}});
        } else {
            previous->time.elapsed = std::min(previous->time.elapsed, elapsed);
        }
    }
}

bool Leaderboard::record(std::size_t level, std::u32string_view player,
                         std::chrono::milliseconds elapsed) {
    auto name = normalizePlayerName(player);
    if (name.empty() || level >= levels::kLabels.size() || elapsed.count() < 0 ||
        m_path.empty()) {
        return false;
    }

    reload();
    const auto previous = std::find_if(m_entries.begin(), m_entries.end(), matchPlayer(level, name));
    if (previous != m_entries.end() && previous->time.elapsed <= elapsed) return true;

    std::error_code error;
    if (m_path.has_parent_path()) std::filesystem::create_directories(m_path.parent_path(), error);
    if (error) return false;

    const auto utf8 = sf::String{name}.toUtf8();
    const std::string line = std::to_string(level) + '\t' + std::to_string(elapsed.count()) + '\t' +
                             std::string(utf8.begin(), utf8.end()) + '\n';
    std::ofstream file(m_path, std::ios::binary | std::ios::app);
    file.write(line.data(), static_cast<std::streamsize>(line.size()));
    file.close();
    if (!file) return false;

    if (previous == m_entries.end()) {
        m_entries.push_back({level, {std::move(name), elapsed}});
    } else {
        previous->time.elapsed = elapsed;
    }
    return true;
}

std::vector<LevelTime> Leaderboard::timesForLevel(std::size_t level) const {
    std::vector<LevelTime> times;
    for (const auto& entry : m_entries) {
        if (entry.level == level) times.push_back(entry.time);
    }
    std::sort(times.begin(), times.end(), [](const LevelTime& a, const LevelTime& b) {
        if (a.elapsed != b.elapsed) return a.elapsed < b.elapsed;
        return a.player < b.player;
    });
    return times;
}

}  // namespace ecos
