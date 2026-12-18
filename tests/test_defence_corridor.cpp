#include "game/defence_corridor.h"
#include "game/defended_world.h"
#include "game/flight.h"
#include "game/meteoroid_field.h"
#include "game/space_map.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <random>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;

// Falling towards +X, to keep the sums simple.
DefenceCorridor sideways()
{
    DefenceCorridor corridor;
    corridor.flow = {1.0f, 0.0f, 0.0f};
    return corridor;
}

// Whether a straight path ends on the world the map defends.
bool fallsOn(const DefendedWorld& world, Vec3 start, Vec3 direction)
{
    const WorldPlace place = placeOf(world, {});
    const Vec3 toCentre = place.centre - start;
    const float along = dot(toCentre, direction);
    return along > 0.0f && length(toCentre - direction * along) < place.radius;
}

Meteoroid rock(Vec3 position, Vec3 velocity)
{
    Meteoroid meteoroid = makeMeteoroid(0, MeteoroidSize::Large, 1, position);
    meteoroid.velocity = velocity;
    return meteoroid;
}

} // namespace

TEST_CASE("the corridor is a cylinder: inside its wall and between its two ends")
{
    const DefenceCorridor corridor = sideways();
    REQUIRE(insideCorridor(corridor, {0.0f, 0.0f, 0.0f}));
    REQUIRE(insideCorridor(corridor, {-99.0f, 0.0f, 49.0f}));
    REQUIRE_FALSE(insideCorridor(corridor, {0.0f, 51.0f, 0.0f}));
    REQUIRE_FALSE(insideCorridor(corridor, {101.0f, 0.0f, 0.0f}));

    REQUIRE(distanceFromCorridor(corridor, {50.0f, 20.0f, 0.0f}) == 0.0f);
    REQUIRE_THAT(distanceFromCorridor(corridor, {0.0f, 60.0f, 0.0f}), WithinAbs(10.0, 1e-3));
    REQUIRE_THAT(distanceFromCorridor(corridor, {-130.0f, 0.0f, 0.0f}), WithinAbs(30.0, 1e-3));
    REQUIRE_THAT(distanceFromCorridor(corridor, {103.0f, 54.0f, 0.0f}), WithinAbs(5.0, 1e-3));
}

TEST_CASE("only what goes out below the foot of the corridor has got past")
{
    const DefenceCorridor corridor = sideways();
    const Vec3 down{8.0f, 0.0f, 0.0f};
    REQUIRE_FALSE(pastCorridor(corridor, {102.0f, 0.0f, 0.0f}, down, 4.0f)); // not wholly
    REQUIRE(pastCorridor(corridor, {105.0f, 0.0f, 0.0f}, down, 4.0f));
    REQUIRE(pastCorridor(corridor, {105.0f, 90.0f, 0.0f}, down, 4.0f)); // out through the wall
    REQUIRE_FALSE(pastCorridor(corridor, {-105.0f, 0.0f, 0.0f}, down * -1.0f, 4.0f));
    REQUIRE_FALSE(pastCorridor(corridor, {0.0f, 90.0f, 0.0f}, {0.0f, 8.0f, 0.0f}, 4.0f));
}

TEST_CASE("every way in comes from over the top, runs inside to the foot and ends on the Moon")
{
    const SpaceMap map = moonDefenceMap();
    REQUIRE(map.corridor.has_value());
    const DefenceCorridor& corridor = *map.corridor;
    REQUIRE_THAT(length(corridor.flow), WithinAbs(1.0, 1e-5));

    std::mt19937 random(7);
    for (int i = 0; i < 2000; ++i) {
        const CorridorPath path = pathDown(corridor, random, 240.0f);
        REQUIRE(alongCorridor(corridor, path.start) < -corridor.halfLength);
        REQUIRE(path.start.y > 100.0f); // high in the sky
        for (float gone = 141.0f; gone < 339.0f; gone += 10.0f) {
            REQUIRE(distanceFromCorridor(corridor, path.start + path.direction * gone) < 3.0f);
        }
        REQUIRE(fallsOn(*map.world, path.start, path.direction));
    }
}

TEST_CASE("the corridor's lines lie on its wall, and a wave of light runs down them")
{
    const DefenceCorridor corridor = sideways();
    const auto stretches = corridorStretches(corridor, 3.0f);
    REQUIRE(stretches.size()
        == static_cast<std::size_t>(defence_corridor::rings * defence_corridor::stretchesPerRing
            + defence_corridor::lines * defence_corridor::stretchesPerLine));
    for (const CorridorStretch& stretch : stretches) {
        for (const Vec3& end : {stretch.from, stretch.to}) {
            REQUIRE_THAT(std::hypot(end.y, end.z), WithinAbs(corridor.radius, 0.01));
            REQUIRE(std::abs(end.x) <= corridor.halfLength + 0.01f);
        }
        REQUIRE(stretch.opacity >= defence_corridor::restingOpacity);
        REQUIRE(stretch.opacity <= 1.0f);
    }

    // The brightest place along it, a moment later, has gone down.
    auto brightest = [&](float seconds) {
        const auto all = corridorStretches(corridor, seconds);
        const auto lines = all.begin() + defence_corridor::rings * defence_corridor::stretchesPerRing;
        const auto best = std::max_element(lines, lines + 25, // the half by the top
            [](const CorridorStretch& a, const CorridorStretch& b) { return a.opacity < b.opacity; });
        return best->from.x;
    };
    const float gone = brightest(1.5f) - brightest(0.7f);
    REQUIRE_THAT(gone, WithinAbs(0.8f * defence_corridor::waveSpeed, 5.0));
}

TEST_CASE("in a corridor the meteoroids come from its top, and those that fall below it are past")
{
    MeteoroidField field(3);
    const DefenceCorridor corridor = sideways();
    field.comeDown(corridor);
    const BoundsSphere bounds;
    field.spawn(bounds);
    field.spawnAimedAt(bounds, {10.0f, 5.0f, 0.0f});
    for (const Meteoroid& meteoroid : field.meteoroids()) {
        REQUIRE(alongCorridor(corridor, meteoroid.position) < -corridor.halfLength);
        REQUIRE(dot(normalized(meteoroid.velocity), corridor.flow) > 0.9f);
    }

    field.clear();
    field.add(rock({90.0f, 0.0f, 0.0f}, {8.0f, 0.0f, 0.0f}));    // down and out
    field.add(rock({-90.0f, 30.0f, 0.0f}, {-8.0f, 0.0f, 0.0f})); // thrown back up
    field.add(rock({0.0f, 45.0f, 20.0f}, {0.0f, 8.0f, 0.0f}));   // out to a side
    for (int i = 0; i < 60 * 15; ++i) {
        field.update(frame, bounds, Difficulty::Easy, std::nullopt, 200.0f, false);
    }
    REQUIRE(field.passed() == 1);
}

TEST_CASE("none is born near a ship waiting at the top of the corridor")
{
    MeteoroidField field(5);
    const DefenceCorridor corridor = sideways();
    field.comeDown(corridor);
    const Vec3 ship{-199.0f, 0.0f, 0.0f};
    for (int i = 0; i < 200; ++i) {
        field.clear();
        field.spawn(BoundsSphere{}, ship);
        REQUIRE(length(field.meteoroids().back().position - ship)
            >= meteoroid_field::clearOfShipAtBirth);
        field.spawnAimedAt(BoundsSphere{}, ship);
        REQUIRE(length(field.meteoroids().back().position - ship)
            >= meteoroid_field::clearOfShipAtBirth);
    }
}

TEST_CASE("the star command's signal shows up gradually, and goes the same way")
{
    CorridorSignal signal;
    REQUIRE(signal.strength() == 0.0f);
    signal.update(true, 0.5f * defence_corridor::fadeSeconds);
    REQUIRE_THAT(signal.strength(), WithinAbs(0.5, 1e-4));
    signal.update(true, 10.0f);
    REQUIRE(signal.strength() == 1.0f);
    signal.update(false, 0.5f * defence_corridor::fadeSeconds);
    REQUIRE_THAT(signal.strength(), WithinAbs(0.5, 1e-4));
    signal.update(false, 10.0f);
    REQUIRE(signal.strength() == 0.0f);
}

TEST_CASE("in the defence of the Moon the ship starts in the corridor, which shows as they come")
{
    Flight flight(moonDefenceMap());
    REQUIRE(flight.shipInsideDefence());
    REQUIRE(flight.corridorStrength() == 0.0f);
    for (int i = 0; i < 60 * 3; ++i) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
    }
    REQUIRE(flight.corridorStrength() == 1.0f);
    flight.reset();
    REQUIRE(flight.corridorStrength() == 0.0f);

    // The other maps have none.
    Flight test(debugMap());
    for (int i = 0; i < 60 * 3; ++i) {
        test.update(frame, frame, FlightInput{}, Difficulty::Easy);
    }
    REQUIRE_FALSE(test.map().corridor.has_value());
    REQUIRE(test.corridorStrength() == 0.0f);
}

TEST_CASE("out through the corridor's wall the ship is out of the defence area")
{
    Flight flight(moonDefenceMap());
    FlightInput ahead;
    ahead.camera.forward = 1.0f;
    // Straight ahead, across the corridor: its wall is 50 units away.
    while (-flight.camera().position().z < 45.0f) {
        flight.update(frame, 0.0f, ahead, Difficulty::Easy);
    }
    REQUIRE(flight.shipInsideDefence());
    while (-flight.camera().position().z < 55.0f) {
        flight.update(frame, 0.0f, ahead, Difficulty::Easy);
    }
    REQUIRE_FALSE(flight.shipInsideDefence());
}
