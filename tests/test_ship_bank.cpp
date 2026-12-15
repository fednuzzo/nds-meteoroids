#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ship_bank.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;
constexpr float degree = 3.14159265f / 180.0f;

// Turning at `speed` radians per second and moving `forward` for `seconds`.
void fly(ShipBank& bank, float speed, float forward, float seconds)
{
    for (float t = 0.0f; t < seconds; t += frame) {
        bank.update(speed * frame, forward, frame);
    }
}

} // namespace

TEST_CASE("turning right banks the ship right, turning left banks it left")
{
    ShipBank right;
    fly(right, 1.0f, 0.0f, 1.0f);
    REQUIRE(right.roll() > 5.0f * degree);

    ShipBank left;
    fly(left, -1.0f, 0.0f, 1.0f);
    REQUIRE(left.roll() < -5.0f * degree);
    REQUIRE_THAT(left.roll(), WithinAbs(-right.roll(), 1e-5));
}

TEST_CASE("going forward dips the tip, going back raises it")
{
    ShipBank ahead;
    fly(ahead, 0.0f, 1.0f, 1.0f);
    REQUIRE(ahead.pitch() < -5.0f * degree);

    ShipBank back;
    fly(back, 0.0f, -1.0f, 1.0f);
    REQUIRE(back.pitch() > 5.0f * degree);
}

TEST_CASE("the ship never leans further than its limits")
{
    ShipBank bank;
    fly(bank, 100.0f, 1.0f, 3.0f);
    REQUIRE(bank.roll() <= ShipBank::largestRoll + 1e-6f);
    REQUIRE(bank.pitch() >= -ShipBank::largestPitch - 1e-6f);
    REQUIRE_THAT(bank.roll(), WithinAbs(ShipBank::largestRoll, 1e-3));
    REQUIRE(ShipBank::largestRoll <= 20.0f * degree + 1e-6f);
    REQUIRE(ShipBank::largestPitch <= 8.0f * degree + 1e-6f);
}

TEST_CASE("when the player stops, the ship settles level within a second")
{
    ShipBank bank;
    fly(bank, 5.0f, 1.0f, 1.0f);
    fly(bank, 0.0f, 0.0f, 1.0f);
    REQUIRE(std::abs(bank.roll()) < 0.5f * degree);
    REQUIRE(std::abs(bank.pitch()) < 0.5f * degree);
}

TEST_CASE("the lean changes smoothly, a little each frame")
{
    ShipBank bank;
    float before = bank.roll();
    for (int i = 0; i < 120; ++i) {
        bank.update(100.0f * frame, 1.0f, frame); // as hard as it goes
        REQUIRE(std::abs(bank.roll() - before) < 2.0f * degree);
        before = bank.roll();
    }
}

TEST_CASE("no time, no change")
{
    ShipBank bank;
    bank.update(1.0f, 1.0f, 0.0f);
    REQUIRE(bank.roll() == 0.0f);
    REQUIRE(bank.pitch() == 0.0f);
}

TEST_CASE("a tilted pose stays square, dips its tip and its right wing")
{
    ShipPose level; // pointing to -Z, up +Y, right +X
    const ShipPose tilted = tiltedPose(level, 10.0f * degree, -5.0f * degree);

    REQUIRE_THAT(length(tilted.forward), WithinAbs(1.0, 1e-5));
    REQUIRE_THAT(length(tilted.up), WithinAbs(1.0, 1e-5));
    REQUIRE_THAT(dot(tilted.forward, tilted.up), WithinAbs(0.0, 1e-5));

    REQUIRE(tilted.forward.y < 0.0f);   // tip down
    REQUIRE(tilted.right().y < 0.0f);   // right wing down
    REQUIRE_THAT(dot(tilted.forward, level.forward), WithinAbs(std::cos(5.0f * degree), 1e-4));
}
