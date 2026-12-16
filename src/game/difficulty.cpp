#include "difficulty.h"

#include <array>

namespace {

struct Level {
    Difficulty difficulty;
    int splits;
    float shieldRechargeSeconds;
    const char* label;
    const char* settingName;
};

constexpr std::array<Level, 4> levels = {{
    {Difficulty::Easy, 1, 5.0f, "Facile", "facile"},
    {Difficulty::Normal, 2, 10.0f, "Normale", "normale"},
    {Difficulty::Hard, 3, 15.0f, "Difficile", "difficile"},
    {Difficulty::Extreme, 4, 30.0f, "Estrema", "estrema"},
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

float shieldRechargeSecondsOf(Difficulty difficulty)
{
    return levelOf(difficulty).shieldRechargeSeconds;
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
