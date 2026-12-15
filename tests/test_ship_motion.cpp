#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ship_motion.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;
const Vec3 ahead{0.0f, 0.0f, -1.0f};

// Pushes `wanted` for `seconds`, and says how far the ship went.
float fly(ShipMotion& motion, Vec3 wanted, float seconds)
{
    float travelled = 0.0f;
    for (float t = 0.0f; t < seconds; t += frame) {
        motion.update(wanted, frame);
        travelled += length(motion.velocity()) * frame;
    }
    return travelled;
}

float speedOf(const ShipMotion& motion)
{
    return length(motion.velocity());
}

} // namespace

TEST_CASE("the ship speeds up quickly, but not at once")
{
    ShipMotion motion;
    motion.update(ahead, frame);
    REQUIRE(speedOf(motion) > 0.0f);
    REQUIRE(speedOf(motion) < ShipMotion::topSpeed / 4.0f);

    fly(motion, ahead, 1.0f);
    REQUIRE(speedOf(motion) > 0.95f * ShipMotion::topSpeed);
    REQUIRE(motion.velocity().z < 0.0f); // the way it was pushed
}

TEST_CASE("letting go, the ship glides a little, then stops")
{
    ShipMotion motion;
    fly(motion, ahead, 2.0f);

    ShipMotion glide = motion;
    fly(glide, {}, 0.1f);
    REQUIRE(speedOf(glide) > 0.5f * ShipMotion::topSpeed); // still going

    const float glided = fly(motion, {}, 2.5f);
    REQUIRE(speedOf(motion) < 0.05f);
    REQUIRE(glided > 1.0f);
    REQUIRE(glided < 6.0f);
}

TEST_CASE("the ship never goes faster than its top speed")
{
    ShipMotion motion;
    for (int i = 0; i < 600; ++i) {
        motion.update(ahead, frame);
        REQUIRE(speedOf(motion) <= ShipMotion::topSpeed + 1e-4f);
    }
}

TEST_CASE("changing direction, the velocity turns smoothly, without jumps")
{
    ShipMotion motion;
    fly(motion, ahead, 2.0f);
    Vec3 before = motion.velocity();
    for (int i = 0; i < 60; ++i) {
        motion.update({1.0f, 0.0f, 0.0f}, frame);
        REQUIRE(length(motion.velocity() - before) < 0.1f * ShipMotion::topSpeed);
        before = motion.velocity();
    }
    REQUIRE(motion.velocity().x > 0.9f * ShipMotion::topSpeed);
}

TEST_CASE("no time, no change in the ship's motion")
{
    ShipMotion motion;
    motion.update(ahead, 0.0f);
    REQUIRE(speedOf(motion) == 0.0f);
}

TEST_CASE("against the edge the ship loses only the push going outwards")
{
    ShipMotion motion;
    fly(motion, normalized(Vec3{1.0f, 0.0f, -1.0f}), 2.0f);
    const Vec3 outward{1.0f, 0.0f, 0.0f};
    motion.stopGoingAlong(outward);
    REQUIRE_THAT(motion.velocity().x, WithinAbs(0.0, 1e-5));
    REQUIRE(motion.velocity().z < -1.0f); // still sliding along

    // Going inwards, nothing is taken away.
    const Vec3 inward = motion.velocity();
    motion.stopGoingAlong(Vec3{0.0f, 0.0f, 1.0f});
    REQUIRE(motion.velocity() == inward);
}

TEST_CASE("reset stops the ship")
{
    ShipMotion motion;
    fly(motion, ahead, 1.0f);
    motion.reset();
    REQUIRE(speedOf(motion) == 0.0f);
}
