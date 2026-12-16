#include "difficulty_screen.h"

#include <array>

namespace {

// The levels in the order they are shown, from the gentlest.
constexpr std::array<Difficulty, 4> levels = {
    Difficulty::Easy, Difficulty::Normal, Difficulty::Hard, Difficulty::Extreme};

std::vector<std::string> levelLabels()
{
    std::vector<std::string> labels;
    for (const Difficulty level : levels) {
        labels.emplace_back(labelOf(level));
    }
    return labels;
}

} // namespace

DifficultyScreen::DifficultyScreen()
    : menu_(levelLabels())
{
}

void DifficultyScreen::open()
{
    for (std::size_t i = 0; i < levels.size(); ++i) {
        if (levels[i] == difficulty_screen::suggested) {
            menu_.select(i);
        }
    }
}

DifficultyChoice DifficultyScreen::update(const MenuInput& input)
{
    if (input.back) {
        return DifficultyChoice::Back;
    }
    return menu_.update(input) ? DifficultyChoice::Chosen : DifficultyChoice::None;
}

Difficulty DifficultyScreen::selected() const
{
    return levels[menu_.selectedIndex()];
}

const Menu& DifficultyScreen::menu() const
{
    return menu_;
}
