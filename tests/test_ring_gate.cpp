#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ring_gate.h"

using Catch::Matchers::WithinAbs;

namespace {

// A ring 20 units ahead, facing the way the ship starts looking (-Z).
RingGate ahead()
{
    RingGate gate;
    gate.centre = {0.0f, 0.0f, -20.0f};
    gate.normal = {0.0f, 0.0f, -1.0f};
    return gate;
}

} // namespace

TEST_CASE("a ring is a thin doughnut: every line runs on its tube")
{
    const RingGate gate = ahead();
    const auto edges = ringGateEdges(gate);
    REQUIRE_FALSE(edges.empty());
    for (const auto& [from, to] : edges) {
        for (const Vec3 point : {from, to}) {
            // Distance from the circle through the middle of the tube.
            const Vec3 offset = point - gate.centre;
            const float acrossPlane = dot(offset, gate.normal);
            const Vec3 inPlane = offset - gate.normal * acrossPlane;
            const float fromMiddle = length(inPlane) - ring_gate::radius;
            REQUIRE_THAT(std::sqrt(fromMiddle * fromMiddle + acrossPlane * acrossPlane),
                WithinAbs(ring_gate::tubeRadius, 1e-4));
        }
    }
}

TEST_CASE("flying through the hole passes through the ring, either way")
{
    const RingGate gate = ahead();
    REQUIRE(passesThrough({0.0f, 0.0f, -19.0f}, {0.0f, 0.0f, -21.0f}, gate));
    REQUIRE(passesThrough({0.0f, 0.0f, -21.0f}, {0.0f, 0.0f, -19.0f}, gate));
    REQUIRE(passesThrough({2.0f, 1.0f, -19.5f}, {2.0f, 1.0f, -20.5f}, gate));
}

TEST_CASE("missing the hole, or not reaching the ring, does not pass through it")
{
    const RingGate gate = ahead();
    // Outside the hole, past the tube.
    REQUIRE_FALSE(passesThrough({5.0f, 0.0f, -19.0f}, {5.0f, 0.0f, -21.0f}, gate));
    // Short of the ring's plane.
    REQUIRE_FALSE(passesThrough({0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -19.0f}, gate));
    // Alongside it, never crossing.
    REQUIRE_FALSE(passesThrough({0.0f, 0.0f, -21.0f}, {0.0f, 3.0f, -21.0f}, gate));
}

TEST_CASE("a course is flown in order: a later ring does not count before its turn")
{
    RingGate second = ahead();
    second.centre = {15.0f, 0.0f, -20.0f};
    second.normal = {1.0f, 0.0f, 0.0f};
    RingCourse course({ahead(), second});
    REQUIRE(course.shown().size() == 1);
    REQUIRE(course.next()->centre == ahead().centre);

    // Through the second first: nothing.
    REQUIRE_FALSE(course.update({14.0f, 0.0f, -20.0f}, {16.0f, 0.0f, -20.0f}));
    REQUIRE(course.passedCount() == 0);

    // Through the first, then the second shows and counts.
    REQUIRE(course.update({0.0f, 0.0f, -19.0f}, {0.0f, 0.0f, -21.0f}));
    REQUIRE(course.passedCount() == 1);
    REQUIRE(course.shown().size() == 2);
    REQUIRE(course.shown()[0].passed);
    REQUIRE(course.update({14.0f, 0.0f, -20.0f}, {16.0f, 0.0f, -20.0f}));
    REQUIRE(course.passedCount() == 2);
    REQUIRE_FALSE(course.next().has_value());
    REQUIRE(course.shown().size() == 2);
}

TEST_CASE("reset makes the whole course yellow again")
{
    RingCourse course({ahead()});
    course.update({0.0f, 0.0f, -19.0f}, {0.0f, 0.0f, -21.0f});
    course.reset();
    REQUIRE(course.passedCount() == 0);
    REQUIRE_FALSE(course.shown()[0].passed);
}
