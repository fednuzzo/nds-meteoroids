#include "difficulty.h"

#include <array>

namespace {

struct Level {
    Difficulty difficulty;
    int splits;
    const char* label;
    const char* settingName;
};

constexpr std::array<Level, 4> levels = {{
    {Difficulty::Easy, 1, "Facile", "facile"},
    {Difficulty::Normal, 2, "Normale", "normale"},
    {Difficulty::Hard, 3, "Difficile", "difficile"},
    {Difficulty::Extreme, 4, "Estrema", "estrema"},
}};

const Level& levelOf(Difficulty difficulty)
{
    return levels[static_cast<std::size_t>(difficulty)];
}

} // namespace

int splitsOf(Difficulty difficulty)
{
    return levelOf(difficulty).splits;
}

const char* labelOf(Difficulty difficulty)
{
    return levelOf(difficulty).label;
}

Difficulty next(Difficulty difficulty)
{
    const auto index = (static_cast<std::size_t>(difficulty) + 1) % levels.size();
    return levels[index].difficulty;
}

const char* settingNameOf(Difficulty difficulty)
{
    return levelOf(difficulty).settingName;
}

std::optional<Difficulty> difficultyFromSettingName(std::string_view name)
{
    for (const Level& level : levels) {
        if (name == level.settingName) {
            return level.difficulty;
        }
    }
    return std::nullopt;
}
