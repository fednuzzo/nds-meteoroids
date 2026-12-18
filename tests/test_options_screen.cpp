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

const MenuInput up = key(&MenuInput::up);
const MenuInput down = key(&MenuInput::down);
const MenuInput enter = key(&MenuInput::confirm);
const MenuInput esc = key(&MenuInput::back);

// The window sizes that fit on a 2560x1440 screen.
const std::vector<Resolution> choices = resolutionsThatFit(2560, 1440);

} // namespace

TEST_CASE("the options start closed, and closed they do nothing")
{
    Settings settings;
    OptionsScreen options(settings);
    REQUIRE_FALSE(options.isOpen());
    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::None);
    REQUIRE(options.update(esc, settings) == OptionsScreenEvent::None);
}

TEST_CASE("the options open on OPZIONI, with Grafica, Interfaccia and Gioco")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);

    REQUIRE(options.isOpen());
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(std::string(options.heading()) == "OPZIONI");
    REQUIRE(options.menu().entries() == std::vector<std::string>{"Grafica", "Interfaccia", "Gioco"});
    REQUIRE(options.menu().selectedIndex() == 0);
}

TEST_CASE("Grafica shows full screen and the window's size")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Graphics);
    REQUIRE(std::string(options.heading()) == "GRAFICA");
    REQUIRE(options.menu().entries() == std::vector<std::string>{
        "Schermo intero: ON", "Risoluzione: 1280x720"});
}

TEST_CASE("Enter on Schermo intero switches it and says so")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(enter, settings); // Grafica

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::Changed);
    REQUIRE_FALSE(settings.graphics.fullscreen);
    REQUIRE(options.menu().entries()[0] == "Schermo intero: OFF");

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::Changed);
    REQUIRE(settings.graphics.fullscreen);
    REQUIRE(settings.interfaceOptions == DebugToggles{}); // untouched
}

TEST_CASE("Enter on Risoluzione goes through the sizes that fit on the screen")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(enter, settings); // Grafica
    options.update(down, settings);  // Risoluzione

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::Changed);
    REQUIRE(settings.graphics.windowWidth == 1600);
    REQUIRE(settings.graphics.windowHeight == 900);
    REQUIRE(options.menu().entries()[1] == "Risoluzione: 1600x900");

    options.update(enter, settings); // 1920x1080
    options.update(enter, settings); // back to 1280x720: 2560x1440 does not fit
    REQUIRE(settings.graphics.windowWidth == 1280);
    REQUIRE(settings.graphics.windowHeight == 720);
    REQUIRE(settings.graphics.fullscreen); // untouched
}

TEST_CASE("a window dragged while the options are open shows its new size")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(enter, settings); // Grafica

    settings.graphics.windowWidth = 1413;
    settings.graphics.windowHeight = 802;
    options.showSettings(settings);
    REQUIRE(options.menu().entries()[1] == "Risoluzione: 1413x802");
    REQUIRE(options.level() == OptionsLevel::Graphics);
}

TEST_CASE("Interfaccia lists the options of the debug scene, ON or OFF")
{
    Settings settings;
    settings.interfaceOptions.distantStars = false;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(down, settings);
    options.update(enter, settings);

    REQUIRE(options.level() == OptionsLevel::Interface);
    REQUIRE(std::string(options.heading()) == "INTERFACCIA");
    REQUIRE(options.menu().entries() == std::vector<std::string>{
        "Sfera dei confini: ON",
        "Riferimento al centro: ON",
        "Pannello informazioni: ON",
        "Stelle lontane: OFF",
        "Sole: ON",
        "Pianeti: ON",
        "Navetta: ON",
        "Mirino: ON",
        "Boe: ON",
        "Obiettivi: ON",
        "Vento: ON",
    });
}

TEST_CASE("Enter on an interface option switches it and says so")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(down, settings);
    options.update(enter, settings); // Interfaccia
    options.update(down, settings);  // Riferimento al centro

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::Changed);
    REQUIRE_FALSE(settings.interfaceOptions.centreMarker);
    REQUIRE(settings.interfaceOptions.boundsSphere);
    REQUIRE(settings.graphics == GraphicsSettings{}); // untouched
    REQUIRE(options.menu().entries()[1] == "Riferimento al centro: OFF");
}

TEST_CASE("Esc goes back one level at a time, then closes the options")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(down, settings);
    options.update(enter, settings); // Interfaccia

    REQUIRE(options.update(esc, settings) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(options.isOpen());
    // The first level still has Interfaccia selected.
    REQUIRE(options.menu().selectedIndex() == 1);

    options.update(up, settings);
    options.update(enter, settings); // Grafica
    REQUIRE(options.update(esc, settings) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Main);

    REQUIRE(options.update(esc, settings) == OptionsScreenEvent::Closed);
    REQUIRE_FALSE(options.isOpen());
}

TEST_CASE("the options open again on their first level and first entry")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(down, settings);
    options.update(enter, settings); // Interfaccia
    options.update(esc, settings);
    options.update(esc, settings); // closed

    settings.interfaceOptions.infoPanel = false; // changed elsewhere meanwhile
    options.open(settings, choices);
    REQUIRE(options.level() == OptionsLevel::Main);
    REQUIRE(options.menu().selectedIndex() == 0);

    options.update(down, settings);
    options.update(enter, settings);
    REQUIRE(options.menu().entries()[2] == "Pannello informazioni: OFF");
    REQUIRE(options.menu().selectedIndex() == 0);
}

TEST_CASE("Gioco shows the difficulty, and Enter moves it to the next level, round again")
{
    Settings settings;
    OptionsScreen options(settings);
    options.open(settings, choices);
    options.update(down, settings);
    options.update(down, settings);
    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::None); // Gioco
    REQUIRE(options.level() == OptionsLevel::Game);
    REQUIRE(std::string(options.heading()) == "GIOCO");
    REQUIRE(options.menu().entries() == std::vector<std::string>{"Difficoltà: Normale"});

    REQUIRE(options.update(enter, settings) == OptionsScreenEvent::Changed);
    REQUIRE(settings.difficulty == Difficulty::Hard);
    REQUIRE(options.menu().entries()[0] == "Difficoltà: Difficile");
    options.update(enter, settings);
    REQUIRE(options.menu().entries()[0] == "Difficoltà: Estrema");
    options.update(enter, settings);
    REQUIRE(settings.difficulty == Difficulty::Easy);
    REQUIRE(options.menu().entries()[0] == "Difficoltà: Facile");

    REQUIRE(options.update(esc, settings) == OptionsScreenEvent::None);
    REQUIRE(options.level() == OptionsLevel::Main);
}
