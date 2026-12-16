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

TEST_CASE("the choice opens on the level saved in the options")
{
    DifficultyScreen screen;
    screen.open(Difficulty::Hard);
    REQUIRE(screen.selected() == Difficulty::Hard);
    screen.open(Difficulty::Easy);
    REQUIRE(screen.selected() == Difficulty::Easy);
}

TEST_CASE("Enter chooses the level selected")
{
    DifficultyScreen screen;
    screen.open(Difficulty::Normal);
    REQUIRE(screen.update(press(&MenuInput::down)) == DifficultyChoice::None);
    REQUIRE(screen.update(press(&MenuInput::confirm)) == DifficultyChoice::Chosen);
    REQUIRE(screen.selected() == Difficulty::Hard);
}

TEST_CASE("Esc goes back without choosing")
{
    DifficultyScreen screen;
    screen.open(Difficulty::Normal);
    REQUIRE(screen.update(press(&MenuInput::back)) == DifficultyChoice::Back);
    REQUIRE(screen.update(MenuInput{}) == DifficultyChoice::None);
}
