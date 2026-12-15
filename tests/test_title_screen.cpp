#include <catch2/catch_test_macros.hpp>

#include "game/title_screen.h"

#include <string>

TEST_CASE("the title screen shows the game's name and how to start")
{
    REQUIRE(std::string(TitleScreen::titleText) == "METEOROIDS");
    REQUIRE(std::string(TitleScreen::promptText) == "Premi Invio per iniziare");
}

TEST_CASE("the prompt is visible as soon as the title screen appears")
{
    TitleScreen titleScreen(1);
    REQUIRE(titleScreen.isPromptVisible());
}

TEST_CASE("the prompt blinks slowly: shown, hidden, then shown again")
{
    TitleScreen titleScreen(1);

    titleScreen.update(0.5f); // 0.5 s: still in the shown part
    REQUIRE(titleScreen.isPromptVisible());

    titleScreen.update(0.5f); // 1.0 s: in the hidden part (0.8 s to 1.2 s)
    REQUIRE_FALSE(titleScreen.isPromptVisible());

    titleScreen.update(0.5f); // 1.5 s: shown again
    REQUIRE(titleScreen.isPromptVisible());
}

TEST_CASE("the title screen has a field of stars behind it")
{
    TitleScreen titleScreen(1);
    REQUIRE(titleScreen.starfield().stars().size() == TitleScreen::starCount);
}
