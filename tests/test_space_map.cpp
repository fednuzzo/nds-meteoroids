#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/flight.h"
#include "game/space_map.h"

using Catch::Matchers::WithinAbs;

namespace {

// A small place unlike the others, away from the origin.
SpaceMap otherMap()
{
    SpaceMap map;
    map.name = "Prova";
    map.defence.centre = {300.0f, -40.0f, 12.0f};
    map.defence.radius = 20.0f;
    map.explorationRadius = 60.0f;
    map.planetSystemSeed = 7;
    map.distantStarCount = 90;
    map.sunTowards = {0.0f, 2.0f, 0.0f};
    map.sunDistance = 900.0f;
    map.buoys = {map.defence.centre + Vec3{5.0f, 0.0f, 0.0f}};
    return map;
}

} // namespace

TEST_CASE("the debug map holds the elements under test, the tutorial's none")
{
    const SpaceMap debug = debugMap();
    REQUIRE(debug.buoys.size() == 4);
    REQUIRE(debug.rings.size() == 3);
    REQUIRE(debug.aliens.size() == 3);
    REQUIRE(debug.bonuses.size() == 1);

    const SpaceMap tutorial = tutorialMap();
    REQUIRE(tutorial.name != debug.name);
    REQUIRE(tutorial.buoys.empty());
    REQUIRE(tutorial.rings.empty());
    REQUIRE(tutorial.aliens.empty());
    REQUIRE(tutorial.bonuses.empty());
}

TEST_CASE("a flight takes its place from the map it is given")
{
    const SpaceMap map = otherMap();
    const Flight flight(map);

    REQUIRE(flight.map().name == "Prova");
    REQUIRE(flight.bounds().radius == 20.0f);
    REQUIRE(flight.exploration().radius == 60.0f);
    REQUIRE(flight.exploration().centre == map.defence.centre);
    REQUIRE(flight.distantStars().size() == 90);
    REQUIRE(flight.buoys().buoys().size() == 1);
    // The ship starts at the centre of the map, wherever that is.
    REQUIRE(flight.camera().position() == map.defence.centre);
    const Vec3 sun = flight.light().sunPosition - map.defence.centre;
    REQUIRE_THAT(length(sun - Vec3{0.0f, 900.0f, 0.0f}), WithinAbs(0.0, 1e-2));
    // Its planets go round its own centre.
    for (const PlanetPose& pose : flight.planetPoses()) {
        REQUIRE(length(pose.centre - map.defence.centre) >= planet_system::innermostOrbit - 1e-1f);
        REQUIRE(length(pose.centre - map.defence.centre) <= planet_system::outermostOrbit + 1e-1f);
    }
}

TEST_CASE("a flight in one map leaves a flight in another as it is")
{
    const Flight tutorial(tutorialMap());
    Flight other(otherMap());

    FlightInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60 * 10; ++frame) {
        other.update(1.0f / 60.0f, 1.0f / 60.0f, forward, Difficulty::Normal);
    }

    // The ship in the small map stopped at its own, nearer edge.
    REQUIRE(length(other.camera().position() - other.exploration().centre) <= 60.0f);
    REQUIRE(tutorial.exploration().radius == 200.0f);
    REQUIRE(tutorial.camera().position() == Vec3{});
}

TEST_CASE("starting over puts the ship and what the map holds back in place")
{
    Flight flight(otherMap());
    flight.startMission(tutorialMission(flight.bounds().centre, Difficulty::Normal));
    REQUIRE(flight.buoys().buoys().size() == 4); // the mission's
    FlightInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60; ++frame) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, forward, Difficulty::Normal);
    }

    flight.reset();

    REQUIRE(flight.camera().position() == otherMap().defence.centre);
    REQUIRE(flight.buoys().buoys().size() == 1); // the map's again
    REQUIRE_FALSE(flight.missionDirector().has_value());
}
