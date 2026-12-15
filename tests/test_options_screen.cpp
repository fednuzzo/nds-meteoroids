#include <catch2/catch_test_macros.hpp>

#include "game/options_screen.h"

#include <string>
#include <vector>

namespace {

MenuInput key(bool MenuInput::*which)
{
    MenuInput input;
    input.*which = true;
    return input;
}

const MenuInput down = key(&MenuInput::down);
const MenuInput enter = key(&MenuInput::confirm);
const MenuInput esc = key(&MenuInput::back);

} // namespace

TEST_CASE("the options start closed, and closed they do nothing")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    REQUIRE_FALSE(options.isOpen());
    REQUIRE(options.update(enter, toggles) == OptionsScreenEvent::None);
    REQUIRE(options.update(esc, toggles) == OptionsScreenEvent::None);
}

TEST_CASE("the options open on OPZIONI, with Grafica and Interfaccia")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    options.open(toggles);

    REQUIRE(options.isOpen());
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(std::string(options.heading()) == "OPZIONI");
    REQUIRE(options.menu().entries() == std::vector<std::string>{"Grafica", "Interfaccia"});
    REQUIRE(options.menu().selectedIndex() == 0);
}

TEST_CASE("Grafica opens a level that only says its options are coming")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    options.open(toggles);

    REQUIRE(options.update(enter, toggles) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Graphics);
    REQUIRE(std::string(options.heading()) == "GRAFICA");
    REQUIRE(options.menu().entries() == std::vector<std::string>{"In arrivo"});

    // Enter on "In arrivo" does nothing.
    REQUIRE(options.update(enter, toggles) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Graphics);
    REQUIRE(toggles == DebugToggles{});
}

TEST_CASE("Interfaccia lists the four options of the debug scene, ON or OFF")
{
    DebugToggles toggles;
    toggles.distantStars = false;
    OptionsScreen options(toggles);
    options.open(toggles);
    options.update(down, toggles);
    options.update(enter, toggles);

    REQUIRE(options.level() == OptionsLevel::Interface);
    REQUIRE(std::string(options.heading()) == "INTERFACCIA");
    REQUIRE(options.menu().entries() == std::vector<std::string>{
        "Sfera dei confini: ON",
        "Riferimento al centro: ON",
        "Pannello informazioni: ON",
        "Stelle lontane: OFF",
    });
}

TEST_CASE("Enter on an interface option switches it and says so")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    options.open(toggles);
    options.update(down, toggles);
    options.update(enter, toggles); // Interfaccia
    options.update(down, toggles);  // Riferimento al centro

    REQUIRE(options.update(enter, toggles) == OptionsScreenEvent::Changed);
    REQUIRE_FALSE(toggles.centreMarker);
    REQUIRE(toggles.boundsSphere);
    REQUIRE(options.menu().entries()[1] == "Riferimento al centro: OFF");
}

TEST_CASE("Esc goes back one level at a time, then closes the options")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    options.open(toggles);
    options.update(down, toggles);
    options.update(enter, toggles); // Interfaccia

    REQUIRE(options.update(esc, toggles) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(options.isOpen());
    // The first level still has Interfaccia selected.
    REQUIRE(options.menu().selectedIndex() == 1);

    options.update(key(&MenuInput::up), toggles);
    options.update(enter, toggles); // Grafica
    REQUIRE(options.update(esc, toggles) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Main);

    REQUIRE(options.update(esc, toggles) == OptionsScreenEvent::Closed);
    REQUIRE_FALSE(options.isOpen());
}

TEST_CASE("the options open again on their first level and first entry")
{
    DebugToggles toggles;
    OptionsScreen options(toggles);
    options.open(toggles);
    options.update(down, toggles);
    options.update(enter, toggles); // Interfaccia
    options.update(esc, toggles);
    options.update(esc, toggles); // closed

    toggles.infoPanel = false; // changed elsewhere meanwhile
    options.open(toggles);
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(options.menu().selectedIndex() == 0);

    options.update(down, toggles);
    options.update(enter, toggles);
    REQUIRE(options.menu().entries()[2] == "Pannello informazioni: OFF");
    REQUIRE(options.menu().selectedIndex() == 0);
}
