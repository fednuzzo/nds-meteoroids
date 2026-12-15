#include <catch2/catch_test_macros.hpp>

#include "game/pause_menu.h"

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

MenuInput esc()
{
    MenuInput input;
    input.back = true;
    return input;
}

} // namespace

TEST_CASE("the pause menu says PAUSA and offers Continua, Opzioni, Torna al titolo")
{
    const PauseMenu pause;
    REQUIRE(std::string(PauseMenu::headingText) == "PAUSA");
    REQUIRE(pause.menu().entries()
        == std::vector<std::string>{"Continua", "Opzioni", "Torna al titolo"});
}

TEST_CASE("the pause menu starts closed, and a closed menu does nothing")
{
    PauseMenu pause;
    REQUIRE_FALSE(pause.isOpen());
    REQUIRE(pause.update(confirm()) == PauseChoice::None);
    REQUIRE(pause.update(esc()) == PauseChoice::None);
    REQUIRE_FALSE(pause.isOpen());
}

TEST_CASE("Continua closes the pause menu")
{
    PauseMenu pause;
    pause.open();
    REQUIRE(pause.isOpen());

    REQUIRE(pause.update(confirm()) == PauseChoice::Continue);
    REQUIRE_FALSE(pause.isOpen());
}

TEST_CASE("Esc closes the pause menu like Continua")
{
    PauseMenu pause;
    pause.open();
    pause.update(down());

    REQUIRE(pause.update(esc()) == PauseChoice::Continue);
    REQUIRE_FALSE(pause.isOpen());
}

TEST_CASE("Opzioni asks for the options and leaves the pause menu open")
{
    PauseMenu pause;
    pause.open();
    pause.update(down());

    REQUIRE(pause.update(confirm()) == PauseChoice::OpenOptions);
    REQUIRE(pause.isOpen());
}

TEST_CASE("Torna al titolo closes the pause menu and asks for the title")
{
    PauseMenu pause;
    pause.open();
    pause.update(down());
    pause.update(down());

    REQUIRE(pause.update(confirm()) == PauseChoice::BackToTitle);
    REQUIRE_FALSE(pause.isOpen());
}

TEST_CASE("the pause menu opens again on Continua")
{
    PauseMenu pause;
    pause.open();
    pause.update(down());
    pause.update(down());
    pause.update(confirm()); // Torna al titolo

    pause.open();
    REQUIRE(pause.menu().selectedIndex() == 0);
}
