#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/planet_system.h"

#include <cmath>
#include <set>

using Catch::Matchers::WithinAbs;
using namespace planet_system;

namespace {

const Vec3 centre{0.0f, 0.0f, 0.0f};
const Vec3 inView = normalized(Vec3{-0.4f, -0.12f, -0.9f});
constexpr float degree = 3.14159265f / 180.0f;

// Many systems, to try the rules on more than one seed.
constexpr unsigned int seedCount = 300;

} // namespace

TEST_CASE("a system has from three to five planets")
{
    std::set<std::size_t> counts;
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::size_t count = planPlanetSystem(seed, inView).size();
        REQUIRE(count >= fewestPlanets);
        REQUIRE(count <= mostPlanets);
        counts.insert(count);
    }
    REQUIRE(counts.size() == 3); // all three counts happen
}

TEST_CASE("the same seed gives the same system")
{
    const std::vector<PlanetPlan> once = planPlanetSystem(42, inView);
    const std::vector<PlanetPlan> again = planPlanetSystem(42, inView);
    REQUIRE(once.size() == again.size());
    for (std::size_t i = 0; i < once.size(); ++i) {
        REQUIRE(once[i].kind == again[i].kind);
        REQUIRE(once[i].radius == again[i].radius);
        REQUIRE(once[i].surfaceSeed == again[i].surfaceSeed);
        REQUIRE(once[i].orbit.distance == again[i].orbit.distance);
        REQUIRE(once[i].orbit.start.x == again[i].orbit.start.x);
        REQUIRE(once[i].spin.periodSeconds == again[i].spin.periodSeconds);
    }
}

TEST_CASE("a system has the Earth, at least three kinds and one gas giant at most")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        std::set<PlanetKind> kinds;
        int giants = 0;
        bool earth = false;
        for (const PlanetPlan& plan : planPlanetSystem(seed, inView)) {
            kinds.insert(plan.kind);
            giants += plan.kind == PlanetKind::Gas ? 1 : 0;
            earth = earth || plan.kind == PlanetKind::Earth;
        }
        REQUIRE(earth);
        REQUIRE(kinds.size() >= 3);
        REQUIRE(giants <= 1);
    }
}

TEST_CASE("sizes and orbits stay within their limits")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        for (const PlanetPlan& plan : planPlanetSystem(seed, inView)) {
            const RadiusRange range = radiusRangeOf(plan.kind);
            REQUIRE(plan.radius >= range.smallest);
            REQUIRE(plan.radius <= range.largest);
            REQUIRE(plan.radius <= largestRadius);

            REQUIRE(plan.orbit.distance >= innermostOrbit - 1e-3f);
            REQUIRE(plan.orbit.distance <= outermostOrbit + 1e-3f);
            REQUIRE(plan.orbit.periodSeconds >= shortestOrbitSeconds);
            REQUIRE(plan.orbit.periodSeconds <= longestOrbitSeconds);
            REQUIRE(plan.spin.periodSeconds >= shortestSpinSeconds);
            REQUIRE(plan.spin.periodSeconds <= longestSpinSeconds);

            // Orbits and axes lean, but not too much.
            REQUIRE(plan.orbit.axis.y >= std::cos(largestOrbitTiltDegrees * degree) - 1e-4f);
            REQUIRE(plan.spin.axis.y >= std::cos(largestSpinTiltDegrees * degree) - 1e-4f);
            // The start lies on the orbit's plane.
            REQUIRE_THAT(dot(plan.orbit.start, plan.orbit.axis), WithinAbs(0.0, 1e-4));
            REQUIRE_THAT(length(plan.orbit.start), WithinAbs(1.0, 1e-4));
        }
    }
}

TEST_CASE("the farther the orbit, the slower the turn round the centre")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        for (std::size_t i = 0; i + 1 < plans.size(); ++i) {
            REQUIRE(plans[i].orbit.distance < plans[i + 1].orbit.distance);
            REQUIRE(plans[i].orbit.periodSeconds < plans[i + 1].orbit.periodSeconds);
        }
    }
}

TEST_CASE("between two neighbouring orbits there is room for both planets")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        for (std::size_t i = 0; i + 1 < plans.size(); ++i) {
            const float room = plans[i + 1].orbit.distance - plans[i].orbit.distance;
            REQUIRE(room >= plans[i].radius + plans[i + 1].radius + orbitMargin - 1e-3f);
        }
    }
}

TEST_CASE("two planets never touch, whenever one looks")
{
    for (unsigned int seed = 0; seed < 40; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        // Every ten seconds of the scene, for more than two hours.
        for (int step = 0; step < 800; ++step) {
            const float seconds = 10.0f * static_cast<float>(step);
            for (std::size_t i = 0; i < plans.size(); ++i) {
                for (std::size_t j = i + 1; j < plans.size(); ++j) {
                    const float apart = length(poseAt(plans[i], centre, seconds).centre
                        - poseAt(plans[j], centre, seconds).centre);
                    REQUIRE(apart > plans[i].radius + plans[j].radius);
                }
            }
        }
    }
}

TEST_CASE("a planet keeps its distance from the centre and comes back after a full turn")
{
    const Vec3 elsewhere{5.0f, -3.0f, 2.0f};
    for (const PlanetPlan& plan : planPlanetSystem(7, inView)) {
        const Vec3 first = poseAt(plan, elsewhere, 0.0f).centre;
        REQUIRE_THAT(length(first - (elsewhere + plan.orbit.start * plan.orbit.distance)),
            WithinAbs(0.0, 1e-3));

        const Vec3 quarter = poseAt(plan, elsewhere, plan.orbit.periodSeconds / 4.0f).centre;
        REQUIRE_THAT(length(quarter - elsewhere), WithinAbs(plan.orbit.distance, 1e-2));
        REQUIRE(length(quarter - first) > plan.orbit.distance); // it has moved

        const Vec3 back = poseAt(plan, elsewhere, plan.orbit.periodSeconds).centre;
        REQUIRE_THAT(length(back - first), WithinAbs(0.0, 1e-2));
    }
}

TEST_CASE("a planet turns on itself, a full turn in its own time")
{
    for (const PlanetPlan& plan : planPlanetSystem(7, inView)) {
        REQUIRE(poseAt(plan, centre, 0.0f).spinAngle == 0.0f);
        REQUIRE_THAT(poseAt(plan, centre, plan.spin.periodSeconds / 2.0f).spinAngle,
            WithinAbs(3.14159265, 1e-3));
        REQUIRE(poseAt(plan, centre, 1.0f).spinAxis.y == plan.spin.axis.y);
    }
}

TEST_CASE("at the start the Earth is as near as its orbit allows to where the player looks")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        for (const PlanetPlan& plan : planPlanetSystem(seed, inView)) {
            if (plan.kind == PlanetKind::Earth) {
                // The first gaze laid flat on the orbit's plane: no point of
                // the orbit is nearer to it.
                const float across = dot(inView, plan.orbit.axis);
                REQUIRE_THAT(dot(plan.orbit.start, inView),
                    WithinAbs(std::sqrt(1.0f - across * across), 1e-4));
                REQUIRE(dot(plan.orbit.start, inView) > 0.99f);
                REQUIRE(plan.orbit.start.y <= 1e-4f); // never above the gaze's height
                break;
            }
        }
    }
}

TEST_CASE("the planets of a system are made where their orbits start")
{
    const std::vector<SystemPlanet> system = makePlanetSystem(centre, 3, inView, 1);
    REQUIRE(system.size() == planPlanetSystem(3, inView).size());
    for (const SystemPlanet& member : system) {
        REQUIRE(member.planet.kind == member.plan.kind);
        REQUIRE(member.planet.radius == member.plan.radius);
        REQUIRE_THAT(length(member.planet.centre - poseAt(member.plan, centre, 0.0f).centre),
            WithinAbs(0.0, 1e-3));
    }
}

TEST_CASE("the Earth needs no spheres of points, the other planets do")
{
    for (const SystemPlanet& member : makePlanetSystem(centre, 3, inView, 1)) {
        const bool none = member.planet.land.points.empty() && member.planet.sea.points.empty();
        REQUIRE(none == (member.plan.kind == PlanetKind::Earth));
    }
}

TEST_CASE("at the start the planets are spread all round, not bunched together")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        for (std::size_t i = 0; i < plans.size(); ++i) {
            for (std::size_t j = i + 1; j < plans.size(); ++j) {
                REQUIRE(dot(plans[i].orbit.start, plans[j].orbit.start)
                    < std::cos(20.0f * degree));
            }
        }
    }
}
