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

TEST_CASE("in the defence of the Moon the sky lies beyond its horizon, the Earth over it")
{
    const SpaceMap map = moonDefenceMap();
    REQUIRE(map.world.has_value());
    const float horizon = horizonDistance(*map.world);
    REQUIRE(map.sunDistance > horizon);
    REQUIRE(map.distantStarRadius > map.sunDistance);
    REQUIRE(map.farthestDrawn > map.distantStarRadius + map.explorationRadius);

    const Flight flight(map);
    REQUIRE(flight.planets().size() == 1);
    const PlanetPose earth = flight.planetPoses()[0];
    REQUIRE(flight.planets()[0].plan.kind == PlanetKind::Earth);
    REQUIRE(length(earth.centre) > horizon);
    REQUIRE(normalized(earth.centre).y > 0.0f);  // over the horizon
    REQUIRE(normalized(earth.centre).z < -0.8f); // ahead on entering
    REQUIRE(flight.makeWorld().has_value());
    REQUIRE_FALSE(Flight(debugMap()).makeWorld().has_value());
}

TEST_CASE("in the defence of the Moon the meteoroids come from the sky, down the corridor")
{
    Flight flight(moonDefenceMap());
    const DefenceCorridor corridor = *flight.map().corridor;
    int born = 0;
    int lastId = 0;
    for (int frame = 0; frame < 60 * 240; ++frame) {
        flight.update(0.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Extreme);
        for (const Meteoroid& meteoroid : flight.meteoroids()) {
            if (meteoroid.id <= lastId || meteoroid.size != MeteoroidSize::Large) {
                continue;
            }
            lastId = meteoroid.id;
            ++born;
            REQUIRE(meteoroid.position.y > 100.0f);
            REQUIRE(alongCorridor(corridor, meteoroid.position) < -corridor.halfLength);
        }
    }
    REQUIRE(born > 30);
    REQUIRE(flight.meteoroidField().passed() > 10);
}
