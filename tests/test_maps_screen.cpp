#include <catch2/catch_test_macros.hpp>

#include "game/maps_screen.h"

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

TEST_CASE("Debug is a menu with Test first, then one entry for each map")
{
    const MapsScreen screen(debugMaps());
    REQUIRE(std::string(MapsScreen::headingText) == "DEBUG");
    REQUIRE(screen.menu().entries() == std::vector<std::string>{"Test", "Luna (difesa)"});
    REQUIRE(screen.selected().name == "Test");
}

TEST_CASE("Enter chooses the map selected, which stays selected the next time")
{
    MapsScreen screen(debugMaps());
    REQUIRE(screen.update(press(&MenuInput::down)) == MapChoice::None);
    REQUIRE(screen.update(press(&MenuInput::confirm)) == MapChoice::Chosen);
    REQUIRE(screen.selected().name == "Luna (difesa)");
    REQUIRE(screen.update(MenuInput{}) == MapChoice::None);
    REQUIRE(screen.selected().name == "Luna (difesa)");
}

TEST_CASE("Esc goes back without choosing a map")
{
    MapsScreen screen(debugMaps());
    REQUIRE(screen.update(press(&MenuInput::back)) == MapChoice::Back);
}
