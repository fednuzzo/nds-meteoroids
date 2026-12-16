#include <catch2/catch_test_macros.hpp>

#include "game/buoy.h"
#include "game/explosion_sound.h"
#include "game/laser_sound.h"
#include "game/lasers.h"
#include "game/menu_sound.h"
#include "game/objective_sound.h"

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

TEST_CASE("the lasers sound with ahmed_abdulaal's Laser, with voices enough for three shots a second")
{
    REQUIRE(std::string(laserShotSound.author) == "ahmed_abdulaal");
    REQUIRE(std::string(laserShotSound.file) == "assets/sounds/ahmed-abdulaal-laser.mp3");
    REQUIRE(laserShotSound.volume > 0.0f);
    REQUIRE(laserShotSound.volume <= 1.0f);
    // As many voices as shots can overlap while one sound lasts.
    REQUIRE(static_cast<float>(laser_sound::voices) >= laser_sound::seconds * laser_shot::shotsPerSecond);
}

TEST_CASE("the explosions sound with freesound_community's Medium Explosion, with voices enough for three hits a second")
{
    REQUIRE(std::string(explosionSound.author) == "freesound_community");
    REQUIRE(std::string(explosionSound.file) == "assets/sounds/freesound-community-medium-explosion.mp3");
    REQUIRE(explosionSound.volume > 0.0f);
    REQUIRE(explosionSound.volume <= 1.0f);
    // As many voices as hits can overlap while one sound lasts.
    REQUIRE(static_cast<float>(explosion_sound::voices)
        >= explosion_sound::seconds * laser_shot::shotsPerSecond);
}

TEST_CASE("an indicator reached sounds freesound_community's Ding")
{
    REQUIRE(std::string(objectiveSound.author) == "freesound_community");
    REQUIRE(std::string(objectiveSound.file) == "assets/sounds/freesound-community-ding.mp3");
    REQUIRE(objectiveSound.volume > 0.0f);
    REQUIRE(objectiveSound.volume <= 1.0f);
    // A buoy takes a second of aiming: two voices cover one sound's length.
    REQUIRE(static_cast<float>(objective_sound::voices) >= objective_sound::seconds / buoy::spotSeconds);
}
