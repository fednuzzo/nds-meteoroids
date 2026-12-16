#include <catch2/catch_test_macros.hpp>

#include "game/difficulty_screen.h"

#include <string>
#include <vector>

namespace {

MenuInput press(bool MenuInput::*key)
{
    MenuInput input;
    input.*key = true;
    return input;
}

} // namespace

TEST_CASE("the choice of the level shows DIFFICOLTÀ and the four levels")
{
    const DifficultyScreen screen;
    REQUIRE(std::string(DifficultyScreen::headingText) == "DIFFICOLTÀ");
    REQUIRE(screen.menu().entries()
        == std::vector<std::string>{"Facile", "Normale", "Difficile", "Estrema"});
}

TEST_CASE("the choice always opens on Normale, as a suggestion")
{
    REQUIRE(difficulty_screen::suggested == Difficulty::Normal);
    DifficultyScreen screen;
    screen.open();
    REQUIRE(screen.selected() == Difficulty::Normal);

    // Even after another level was chosen the time before.
    screen.update(press(&MenuInput::down));
    screen.update(press(&MenuInput::down));
    REQUIRE(screen.update(press(&MenuInput::confirm)) == DifficultyChoice::Chosen);
    REQUIRE(screen.selected() == Difficulty::Extreme);
    screen.open();
    REQUIRE(screen.selected() == Difficulty::Normal);
}

TEST_CASE("Enter chooses the level selected")
{
    DifficultyScreen screen;
    screen.open();
    REQUIRE(screen.update(press(&MenuInput::down)) == DifficultyChoice::None);
    REQUIRE(screen.update(press(&MenuInput::confirm)) == DifficultyChoice::Chosen);
    REQUIRE(screen.selected() == Difficulty::Hard);
}

TEST_CASE("Esc goes back without choosing")
{
    DifficultyScreen screen;
    screen.open();
    REQUIRE(screen.update(press(&MenuInput::back)) == DifficultyChoice::Back);
    REQUIRE(screen.update(MenuInput{}) == DifficultyChoice::None);
}
