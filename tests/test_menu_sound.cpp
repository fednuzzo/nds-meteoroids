#include <catch2/catch_test_macros.hpp>

#include "game/menu_sound.h"

#include <string>

namespace {

MenuInput press(bool MenuInput::*key)
{
    MenuInput input;
    input.*key = true;
    return input;
}

} // namespace

TEST_CASE("the menus click with aceeldon's Click Button, from the sounds folder")
{
    REQUIRE(std::string(menuClickSound.title) == "Click Button");
    REQUIRE(std::string(menuClickSound.author) == "aceeldon");
    REQUIRE(std::string(menuClickSound.file) == "assets/sounds/aceeldon-click-button.mp3");
    REQUIRE(menuClickSound.volume > 0.0f);
    REQUIRE(menuClickSound.volume <= 1.0f);
}

TEST_CASE("a menu clicks when an entry is moved to, chosen, or left with Esc")
{
    REQUIRE(menuClicks(press(&MenuInput::up)));
    REQUIRE(menuClicks(press(&MenuInput::down)));
    REQUIRE(menuClicks(press(&MenuInput::confirm)));
    REQUIRE(menuClicks(press(&MenuInput::back)));
}

TEST_CASE("no key, no click; and Esc is silent where it does nothing")
{
    REQUIRE_FALSE(menuClicks(MenuInput{}));
    REQUIRE_FALSE(menuClicks(press(&MenuInput::back), false));
    REQUIRE(menuClicks(press(&MenuInput::down), false));
}
