#include <catch2/catch_test_macros.hpp>

#include "game/options_menu.h"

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

TEST_CASE("an option's entry says its name and ON or OFF")
{
    REQUIRE(optionEntryText("Stelle lontane", true) == "Stelle lontane: ON");
    REQUIRE(optionEntryText("Stelle lontane", false) == "Stelle lontane: OFF");
}

TEST_CASE("the options menu has one entry for each thing of the scene")
{
    DebugToggles toggles;
    toggles.centreMarker = false;
    const OptionsMenu options(toggles);

    REQUIRE(options.menu().entries() == std::vector<std::string>{
        "Sfera dei confini: ON",
        "Riferimento al centro: OFF",
        "Pannello informazioni: ON",
        "Stelle lontane: ON",
        "Sole: ON",
        "Pianeti: ON",
        "Navetta: ON",
        "Mirino: ON",
        "Boe: ON",
        "Obiettivi: ON",
        "Vento: ON",
    });
}

TEST_CASE("Enter switches only the chosen option, and its entry follows")
{
    DebugToggles toggles;
    OptionsMenu options(toggles);
    options.update(down(), toggles);
    options.update(down(), toggles); // Pannello informazioni

    REQUIRE(options.update(confirm(), toggles) == OptionsChoice::Changed);
    REQUIRE_FALSE(toggles.infoPanel);
    REQUIRE(toggles.boundsSphere);
    REQUIRE(toggles.centreMarker);
    REQUIRE(toggles.distantStars);
    REQUIRE(toggles.sun);
    REQUIRE(toggles.planets);
    REQUIRE(toggles.ship);
    REQUIRE(toggles.aim);
    REQUIRE(toggles.buoys);
    REQUIRE(toggles.objectives);
    REQUIRE(toggles.wind);
    REQUIRE(options.menu().entries()[2] == "Pannello informazioni: OFF");

    REQUIRE(options.update(confirm(), toggles) == OptionsChoice::Changed);
    REQUIRE(toggles.infoPanel);
    REQUIRE(options.menu().entries()[2] == "Pannello informazioni: ON");
}

TEST_CASE("Esc asks to go back and changes nothing")
{
    DebugToggles toggles;
    OptionsMenu options(toggles);

    MenuInput esc;
    esc.back = true;
    REQUIRE(options.update(esc, toggles) == OptionsChoice::Back);
    REQUIRE(options.update(down(), toggles) == OptionsChoice::None);

    const DebugToggles untouched;
    REQUIRE(toggles.boundsSphere == untouched.boundsSphere);
    REQUIRE(toggles.centreMarker == untouched.centreMarker);
    REQUIRE(toggles.infoPanel == untouched.infoPanel);
    REQUIRE(toggles.distantStars == untouched.distantStars);
    REQUIRE(toggles.sun == untouched.sun);
    REQUIRE(toggles.planets == untouched.planets);
    REQUIRE(toggles.ship == untouched.ship);
    REQUIRE(toggles.aim == untouched.aim);
}

TEST_CASE("the options menu opens on its first entry, showing the options as they are")
{
    DebugToggles toggles;
    OptionsMenu options(toggles);
    options.update(down(), toggles);

    toggles.distantStars = false; // changed elsewhere meanwhile
    options.open(toggles);

    REQUIRE(options.menu().selectedIndex() == 0);
    REQUIRE(options.menu().entries()[3] == "Stelle lontane: OFF");
}
