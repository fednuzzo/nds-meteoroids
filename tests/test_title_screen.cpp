#include <catch2/catch_test_macros.hpp>

#include "game/title_screen.h"

#include <string>
#include <vector>

namespace {

MenuInput down()
{
    MenuInput input;
    input.down = true;
    return input;
}

MenuInput confirm()
{
    MenuInput input;
    input.confirm = true;
    return input;
}

} // namespace

TEST_CASE("the title screen shows the game's name and a menu with Nuova campagna, Debug, Opzioni and Esci")
{
    TitleScreen titleScreen(1);

    REQUIRE(std::string(TitleScreen::titleText) == "METEOROIDS");
    REQUIRE(titleScreen.menu().entries()
        == std::vector<std::string>{"Nuova campagna", "Debug", "Opzioni", "Esci"});
    REQUIRE(titleScreen.menu().selectedIndex() == 0);
}

TEST_CASE("Enter on Nuova campagna asks for a new campaign")
{
    TitleScreen titleScreen(1);
    REQUIRE(titleScreen.update(0.0f, confirm()) == TitleChoice::NewCampaign);
}

TEST_CASE("Enter on Debug asks for the debug scene")
{
    TitleScreen titleScreen(1);
    titleScreen.update(0.0f, down());
    REQUIRE(titleScreen.update(0.0f, confirm()) == TitleChoice::OpenDebug);
}

TEST_CASE("Enter on Opzioni asks for the options")
{
    TitleScreen titleScreen(1);
    titleScreen.update(0.0f, down());
    REQUIRE(titleScreen.update(0.0f, down()) == TitleChoice::None);
    REQUIRE(titleScreen.update(0.0f, confirm()) == TitleChoice::OpenOptions);
}

TEST_CASE("Enter on Esci asks to quit the game")
{
    TitleScreen titleScreen(1);
    titleScreen.update(0.0f, down());
    titleScreen.update(0.0f, down());
    REQUIRE(titleScreen.update(0.0f, down()) == TitleChoice::None);
    REQUIRE(titleScreen.update(0.0f, confirm()) == TitleChoice::Quit);
}

TEST_CASE("Esc and no key at all choose nothing on the title screen")
{
    TitleScreen titleScreen(1);

    MenuInput esc;
    esc.back = true;
    REQUIRE(titleScreen.update(0.5f, esc) == TitleChoice::None);
    REQUIRE(titleScreen.update(0.5f, MenuInput{}) == TitleChoice::None);
}

TEST_CASE("the title screen has a field of stars behind it")
{
    TitleScreen titleScreen(1);
    REQUIRE(titleScreen.starfield().stars().size() == TitleScreen::starCount);
}
