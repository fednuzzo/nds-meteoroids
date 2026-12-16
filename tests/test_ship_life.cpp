#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ship_life.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("the ship starts there, never destroyed")
{
    const ShipLife life;
    REQUIRE(life.alive());
    REQUIRE(life.destroyed() == 0);
}

TEST_CASE("destroyed, the ship is gone where it was struck, and the count goes up")
{
    ShipLife life;
    life.destroy({1.0f, 2.0f, 3.0f});
    REQUIRE_FALSE(life.alive());
    REQUIRE(life.destroyed() == 1);
    REQUIRE(life.wreckAt() == Vec3{1.0f, 2.0f, 3.0f});
    REQUIRE(life.secondsSinceDestroyed() == 0.0f);
}

TEST_CASE("the ship comes back only after its wait, and only with the centre clear")
{
    ShipLife life;
    life.destroy({});
    REQUIRE_FALSE(life.update(ship_life::returnSeconds - 0.1f, true)); // too soon
    REQUIRE_FALSE(life.alive());
    REQUIRE_FALSE(life.update(0.2f, false)); // waited, but a meteoroid is near the centre
    REQUIRE_FALSE(life.alive());
    REQUIRE(life.update(0.0f, true)); // clear now: back at once, even with time stopped
    REQUIRE(life.alive());
    REQUIRE_FALSE(life.update(1.0f, true)); // it only comes back once
    REQUIRE(life.destroyed() == 1);
}

TEST_CASE("the wait follows the scene's time: stopped, the ship does not come back")
{
    ShipLife life;
    life.destroy({});
    for (int i = 0; i < 100; ++i) {
        REQUIRE_FALSE(life.update(0.0f, true));
    }
    REQUIRE_FALSE(life.alive());
}

TEST_CASE("the flash of the ship's end is brightest at once and gone in half a second")
{
    REQUIRE(wreckFlashStrength(0.0f) == 1.0f);
    REQUIRE(wreckFlashStrength(0.25f) > 0.0f);
    REQUIRE(wreckFlashStrength(0.25f) < 1.0f);
    REQUIRE(wreckFlashStrength(ship_life::flashSeconds) == 0.0f);
    REQUIRE(wreckFlashStrength(5.0f) == 0.0f);
}

TEST_CASE("reset brings the ship back at once, with the count at zero")
{
    ShipLife life;
    life.destroy({});
    life.destroy({});
    life.reset();
    REQUIRE(life.alive());
    REQUIRE(life.destroyed() == 0);
    REQUIRE(wreckFlashStrength(life.secondsSinceDestroyed()) == 0.0f);
}
