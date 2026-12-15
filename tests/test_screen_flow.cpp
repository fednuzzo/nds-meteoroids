#include <catch2/catch_test_macros.hpp>

#include "game/screen_flow.h"

TEST_CASE("the game starts on the title screen")
{
    REQUIRE(firstScreen == Screen::Title);
}

TEST_CASE("pressing Enter on the title screen starts the match")
{
    REQUIRE(nextScreen(Screen::Title, true) == Screen::Playing);
}

TEST_CASE("the title screen stays until Enter is pressed")
{
    REQUIRE(nextScreen(Screen::Title, false) == Screen::Title);
}

TEST_CASE("pressing Enter during the match changes nothing")
{
    REQUIRE(nextScreen(Screen::Playing, true) == Screen::Playing);
    REQUIRE(nextScreen(Screen::Playing, false) == Screen::Playing);
}
