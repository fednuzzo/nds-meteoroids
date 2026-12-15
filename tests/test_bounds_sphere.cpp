#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/bounds_sphere.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr double tolerance = 1e-3;

const BoundsSphere sphere{}; // centre at the origin, radius 50
const float limit = sphere.radius - BoundsSphere::edgeMargin;

} // namespace

TEST_CASE("a point inside the sphere stays where it is")
{
    const Vec3 inside{10.0f, -5.0f, 20.0f};
    const Vec3 kept = keepInside(sphere, inside);

    REQUIRE(kept.x == inside.x);
    REQUIRE(kept.y == inside.y);
    REQUIRE(kept.z == inside.z);
}

TEST_CASE("a point outside the sphere is brought back onto its limit")
{
    const Vec3 outside{0.0f, 0.0f, -80.0f};
    const Vec3 kept = keepInside(sphere, outside);

    // Same direction from the centre, at the limit.
    REQUIRE_THAT(kept.x, WithinAbs(0.0, tolerance));
    REQUIRE_THAT(kept.y, WithinAbs(0.0, tolerance));
    REQUIRE_THAT(kept.z, WithinAbs(-limit, tolerance));
}

TEST_CASE("a point outside in a diagonal direction keeps that direction")
{
    const Vec3 outside{60.0f, 80.0f, 0.0f}; // 100 from the centre
    const Vec3 kept = keepInside(sphere, outside);

    REQUIRE_THAT(length(kept), WithinAbs(limit, tolerance));
    REQUIRE_THAT(kept.x, WithinAbs(0.6 * limit, tolerance));
    REQUIRE_THAT(kept.y, WithinAbs(0.8 * limit, tolerance));
}

TEST_CASE("moving along the edge slides instead of stopping")
{
    // At the edge, straight ahead of the centre, a step sideways.
    const Vec3 onEdge{0.0f, 0.0f, -limit};
    const Vec3 stepSideways = onEdge + Vec3{1.0f, 0.0f, 0.0f};

    const Vec3 kept = keepInside(sphere, stepSideways);

    REQUIRE(kept.x > 0.0f); // it moved sideways
    REQUIRE_THAT(length(kept), WithinAbs(limit, tolerance)); // still on the edge
}

TEST_CASE("each circle has the points it was asked for")
{
    REQUIRE(circlePoints(sphere, Axis::X, 64).size() == 64);
    REQUIRE(circlePoints(sphere, Axis::Y, 8).size() == 8);
}

TEST_CASE("every point of a circle lies on the sphere, round its axis")
{
    for (const Vec3& point : circlePoints(sphere, Axis::X, 64)) {
        REQUIRE_THAT(length(point), WithinAbs(sphere.radius, tolerance));
        REQUIRE_THAT(point.x, WithinAbs(0.0, tolerance));
    }
    for (const Vec3& point : circlePoints(sphere, Axis::Y, 64)) {
        REQUIRE_THAT(length(point), WithinAbs(sphere.radius, tolerance));
        REQUIRE_THAT(point.y, WithinAbs(0.0, tolerance));
    }
    for (const Vec3& point : circlePoints(sphere, Axis::Z, 64)) {
        REQUIRE_THAT(length(point), WithinAbs(sphere.radius, tolerance));
        REQUIRE_THAT(point.z, WithinAbs(0.0, tolerance));
    }
}

TEST_CASE("the circles follow the sphere when its centre moves")
{
    const BoundsSphere moved{Vec3{5.0f, 0.0f, 0.0f}, 10.0f};

    for (const Vec3& point : circlePoints(moved, Axis::Y, 16)) {
        REQUIRE_THAT(length(point - moved.centre), WithinAbs(moved.radius, tolerance));
    }
}
