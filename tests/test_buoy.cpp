#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/buoy.h"

#include <cmath>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

// Looking from the centre straight at `target`.
Sightline lookingAt(Vec3 target)
{
    return {Vec3{}, target};
}

// A buoy 30 units ahead, towards -Z, as the debug scene starts.
Buoy ahead()
{
    Buoy buoy;
    buoy.position = {0.0f, 0.0f, -30.0f};
    return buoy;
}

} // namespace

TEST_CASE("a buoy is an octahedron: twelve edges between its six corners")
{
    const Buoy buoy = ahead();
    const auto edges = buoyEdges(buoy);
    REQUIRE(edges.size() == 12);
    for (const auto& [from, to] : edges) {
        // Every corner is buoy::size from the middle...
        REQUIRE_THAT(length(from - buoy.position), WithinAbs(buoy::size, 1e-4));
        REQUIRE_THAT(length(to - buoy.position), WithinAbs(buoy::size, 1e-4));
        // ...and every edge joins two neighbouring corners, never opposite ones.
        REQUIRE_THAT(length(to - from), WithinAbs(buoy::size * std::sqrt(2.0f), 1e-4));
    }
}

TEST_CASE("a buoy turns on itself round the vertical, keeping its top and bottom")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}});
    const auto before = buoyEdges(buoys.buoys()[0]);
    buoys.update(1.0f, std::nullopt);
    const Buoy& turned = buoys.buoys()[0];
    REQUIRE_THAT(turned.spin,
        WithinAbs(buoy::spinDegreesPerSecond * std::numbers::pi_v<float> / 180.0f, 1e-4));

    const auto after = buoyEdges(turned);
    // The first edge starts at the top, which does not move...
    REQUIRE_THAT(length(after[0].first - before[0].first), WithinAbs(0.0f, 1e-4));
    // ...while the waist has turned.
    REQUIRE(length(after[0].second - before[0].second) > 0.1f);
}

TEST_CASE("the reticle is on a buoy when the line from the eye passes within its size")
{
    const Buoy buoy = ahead();
    REQUIRE(isAimedAt(lookingAt({0.0f, 0.0f, -60.0f}), buoy));
    // A little to the side, still within its size.
    REQUIRE(isAimedAt(lookingAt({0.0f, buoy::size * 0.9f * 2.0f, -60.0f}), buoy));
    // Too far to the side.
    REQUIRE_FALSE(isAimedAt(lookingAt({0.0f, buoy::size * 1.5f * 2.0f, -60.0f}), buoy));
    // Looking the other way: the buoy is behind the eye.
    REQUIRE_FALSE(isAimedAt(lookingAt({0.0f, 0.0f, 60.0f}), buoy));
}

TEST_CASE("a buoy is found after a second with the reticle on it")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}});
    const Sightline sight = lookingAt({0.0f, 0.0f, -60.0f});

    REQUIRE(buoys.update(0.5f, sight) == 0);
    REQUIRE_THAT(buoyGreenness(buoys.buoys()[0]), WithinAbs(0.5f, 1e-4));
    REQUIRE_FALSE(buoys.buoys()[0].spotted);

    REQUIRE(buoys.update(0.5f, sight) == 1);
    REQUIRE(buoys.buoys()[0].spotted);
    REQUIRE(buoys.spottedCount() == 1);

    // Once found it counts once, and stays green.
    REQUIRE(buoys.update(1.0f, sight) == 0);
    REQUIRE(buoys.update(1.0f, lookingAt({0.0f, 0.0f, 60.0f})) == 0);
    REQUIRE_THAT(buoyGreenness(buoys.buoys()[0]), WithinAbs(1.0f, 1e-6));
}

TEST_CASE("a buoy the reticle leaves before the second is up goes back to yellow")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}});
    buoys.update(0.9f, lookingAt({0.0f, 0.0f, -60.0f}));
    buoys.update(0.1f, lookingAt({60.0f, 0.0f, 0.0f}));
    REQUIRE_THAT(buoyGreenness(buoys.buoys()[0]), WithinAbs(0.0f, 1e-6));

    // It starts again from the beginning.
    REQUIRE(buoys.update(0.9f, lookingAt({0.0f, 0.0f, -60.0f})) == 0);
    REQUIRE_FALSE(buoys.buoys()[0].spotted);
}

TEST_CASE("without a sightline no buoy is looked at")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}});
    buoys.update(0.5f, lookingAt({0.0f, 0.0f, -60.0f}));
    REQUIRE(buoys.update(1.0f, std::nullopt) == 0);
    REQUIRE_THAT(buoyGreenness(buoys.buoys()[0]), WithinAbs(0.0f, 1e-6));
}

TEST_CASE("of two buoys in line, the nearer one is looked at first")
{
    Buoys buoys({{0.0f, 0.0f, -60.0f}, {0.0f, 0.0f, -30.0f}});
    const Sightline sight = lookingAt({0.0f, 0.0f, -90.0f});
    REQUIRE(buoys.update(1.0f, sight) == 1);
    REQUIRE_FALSE(buoys.buoys()[0].spotted);
    REQUIRE(buoys.buoys()[1].spotted);

    // Then the one behind it.
    REQUIRE(buoys.update(1.0f, sight) == 1);
    REQUIRE(buoys.spottedCount() == 2);
}

TEST_CASE("a buoy goes from yellow to green as it is found")
{
    Buoy buoy = ahead();
    const Rgb waiting = buoyColour(buoy);
    REQUIRE_THAT(waiting.red, WithinAbs(buoy::waiting.red, 1e-6));
    REQUIRE_THAT(waiting.green, WithinAbs(buoy::waiting.green, 1e-6));

    buoy.aimedSeconds = buoy::spotSeconds / 2.0f;
    const Rgb halfway = buoyColour(buoy);
    REQUIRE(halfway.red < buoy::waiting.red);
    REQUIRE(halfway.red > buoy::found.red);

    buoy.spotted = true;
    const Rgb found = buoyColour(buoy);
    REQUIRE_THAT(found.red, WithinAbs(buoy::found.red, 1e-6));
    REQUIRE_THAT(found.green, WithinAbs(buoy::found.green, 1e-6));
}

TEST_CASE("reset puts every buoy back to yellow, where it was")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}, {30.0f, 0.0f, 0.0f}});
    buoys.update(1.0f, lookingAt({0.0f, 0.0f, -60.0f}));
    REQUIRE(buoys.spottedCount() == 1);

    buoys.reset();
    REQUIRE(buoys.spottedCount() == 0);
    REQUIRE(buoys.buoys()[0].position == Vec3{0.0f, 0.0f, -30.0f});
    REQUIRE_THAT(buoys.buoys()[0].spin, WithinAbs(0.0f, 1e-6));
}

TEST_CASE("the buoys not found yet are the targets the player is pointed to")
{
    Buoys buoys({{0.0f, 0.0f, -30.0f}, {30.0f, 0.0f, 0.0f}});
    REQUIRE(buoys.waitingPositions().size() == 2);

    buoys.update(1.0f, lookingAt({0.0f, 0.0f, -60.0f}));
    REQUIRE(buoys.waitingPositions() == std::vector<Vec3>{{30.0f, 0.0f, 0.0f}});

    buoys.update(1.0f, lookingAt({60.0f, 0.0f, 0.0f}));
    REQUIRE(buoys.waitingPositions().empty());
}
