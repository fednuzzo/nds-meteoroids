#include <catch2/catch_test_macros.hpp>

#include "game/screen_flow.h"

namespace {

ScreenInput debugChosen()
{
    ScreenInput input;
    input.debugChosen = true;
    return input;
}

ScreenInput backToTitleChosen()
{
    ScreenInput input;
    input.backToTitleChosen = true;
    return input;
}

const ScreenInput nothingPressed{};

} // namespace

TEST_CASE("the game starts on the title screen")
{
    REQUIRE(firstScreen == Screen::Title);
}

TEST_CASE("choosing Debug on the title screen opens the debug scene")
{
    REQUIRE(nextScreen(Screen::Title, debugChosen()) == Screen::Debug);
}

TEST_CASE("the title screen stays until Debug is chosen")
{
    REQUIRE(nextScreen(Screen::Title, nothingPressed) == Screen::Title);
    REQUIRE(nextScreen(Screen::Title, backToTitleChosen()) == Screen::Title);
}

TEST_CASE("choosing Torna al titolo in the debug scene goes back to the title")
{
    REQUIRE(nextScreen(Screen::Debug, backToTitleChosen()) == Screen::Title);
}

TEST_CASE("the debug scene stays until Torna al titolo is chosen")
{
    REQUIRE(nextScreen(Screen::Debug, nothingPressed) == Screen::Debug);
    REQUIRE(nextScreen(Screen::Debug, debugChosen()) == Screen::Debug);
}
