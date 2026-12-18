#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/flight.h"
#include "game/wind.h"

#include <algorithm>
#include <cmath>
#include <vector>

using Catch::Matchers::WithinAbs;

namespace {

std::vector<Vec3> dust()
{
    return makeWindMotes(wind::moteCount, wind::reach, wind::seed);
}

constexpr Vec3 ahead{0.0f, 0.0f, -ShipMotion::topSpeed};

} // namespace

TEST_CASE("the wind cannot be seen while the ship stands still")
{
    REQUIRE(windStreaks(dust(), {}, {}).empty());
}

TEST_CASE("the wind's streaks lie along the ship's way and trail off ahead of it")
{
    const std::vector<WindStreak> streaks = windStreaks(dust(), {}, ahead);
    REQUIRE(streaks.size() > 50);
    for (const WindStreak& streak : streaks) {
        const Vec3 along = streak.tail - streak.head;
        REQUIRE_THAT(length(along - ahead * wind::trailSeconds), WithinAbs(0.0, 1e-4));
    }
}

TEST_CASE("the faster the ship, the longer and clearer the streaks")
{
    const std::vector<WindStreak> slow = windStreaks(dust(), {}, ahead * 0.25f);
    const std::vector<WindStreak> fast = windStreaks(dust(), {}, ahead);
    REQUIRE(slow.size() == fast.size());
    for (std::size_t i = 0; i < slow.size(); ++i) {
        REQUIRE(slow[i].opacity < fast[i].opacity);
        REQUIRE(length(slow[i].tail - slow[i].head) < length(fast[i].tail - fast[i].head));
    }
}

TEST_CASE("the dust stands still in space while the ship flies through it")
{
    // One mote ahead of the eye: a step forward brings it nearer by as much.
    const std::vector<Vec3> one{{1.0f, 0.5f, -8.0f}};
    const std::vector<WindStreak> before = windStreaks(one, {}, ahead);
    const std::vector<WindStreak> after = windStreaks(one, {0.0f, 0.0f, -2.0f}, ahead);
    REQUIRE(before.size() == 1);
    REQUIRE(after.size() == 1);
    REQUIRE_THAT(length(before[0].head - after[0].head), WithinAbs(0.0, 1e-5));
}

TEST_CASE("there is dust round the ship wherever it goes, and never out of reach")
{
    for (const Vec3 eye : {Vec3{}, Vec3{199.0f, 0.0f, 0.0f}, Vec3{-90.0f, 120.0f, -75.0f}}) {
        const std::vector<WindStreak> streaks = windStreaks(dust(), eye, ahead);
        REQUIRE(streaks.size() > 50);
        for (const WindStreak& streak : streaks) {
            const float distance = length(streak.head - eye);
            REQUIRE(distance < wind::reach);
            REQUIRE(distance > wind::nearest);
            REQUIRE(streak.opacity <= wind::strongest);
        }
    }
}

TEST_CASE("no streak pops in or out: they fade at the edge and near the eye")
{
    auto opacityAt = [](float distance) {
        const std::vector<WindStreak> streaks = windStreaks({{0.0f, 0.0f, -distance}}, {}, ahead);
        return streaks.empty() ? 0.0f : streaks[0].opacity;
    };
    REQUIRE(opacityAt(wind::reach - 0.1f) < 0.02f);
    REQUIRE(opacityAt(wind::nearest + 0.05f) < 0.02f);
    REQUIRE_THAT(opacityAt(wind::nearClear + 0.5f), WithinAbs(wind::strongest, 1e-4));
}

TEST_CASE("in flight the wind rises as the ship speeds up and drops as it stops")
{
    Flight flight{tutorialMap()};
    REQUIRE(flight.windStreaks().empty());

    FlightInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60; ++frame) {
        flight.update(1.0f / 60.0f, 0.0f, forward, Difficulty::Normal);
    }
    REQUIRE(flight.windStreaks().size() > 50);

    for (int frame = 0; frame < 60 * 5; ++frame) {
        flight.update(1.0f / 60.0f, 0.0f, FlightInput{}, Difficulty::Normal);
    }
    for (const WindStreak& streak : flight.windStreaks()) {
        REQUIRE(streak.opacity < 0.01f);
    }
}
