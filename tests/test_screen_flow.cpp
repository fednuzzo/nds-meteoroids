#include <catch2/catch_test_macros.hpp>

#include "game/screen_flow.h"

namespace {

ScreenInput debugChosen()
{
    ScreenInput input;
    input.debugChosen = true;
    return input;
}

ScreenInput backspace()
{
    ScreenInput input;
    input.backPressed = true;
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
    REQUIRE(nextScreen(Screen::Title, backspace()) == Screen::Title);
}

TEST_CASE("pressing Backspace in the debug scene goes back to the title")
{
    REQUIRE(nextScreen(Screen::Debug, backspace()) == Screen::Title);
}

TEST_CASE("the debug scene stays until Backspace is pressed")
{
    REQUIRE(nextScreen(Screen::Debug, nothingPressed) == Screen::Debug);
    REQUIRE(nextScreen(Screen::Debug, debugChosen()) == Screen::Debug);
}
