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

TEST_CASE("the edge warns only near the edge, rising smoothly to full on it")
{
    const BoundsSphere wide{{}, 200.0f};
    const float warn = exploration_edge::warningDistance;

    REQUIRE(edgeWarning(wide, {}, warn) == 0.0f);
    REQUIRE(edgeWarning(wide, {0.0f, 0.0f, 200.0f - warn - 1.0f}, warn) == 0.0f);
    REQUIRE(edgeWarning(wide, {0.0f, 0.0f, 200.0f - warn}, warn) == 0.0f);
    REQUIRE_THAT(edgeWarning(wide, {0.0f, 0.0f, 200.0f}, warn), WithinAbs(1.0, tolerance));

    // Halfway through the warning band it is half; and it keeps rising.
    REQUIRE_THAT(edgeWarning(wide, {200.0f - warn / 2.0f, 0.0f, 0.0f}, warn), WithinAbs(0.5, tolerance));
    float before = 0.0f;
    for (float toEdge = warn; toEdge >= 0.0f; toEdge -= 1.0f) {
        const float now = edgeWarning(wide, {0.0f, -(200.0f - toEdge), 0.0f}, warn);
        REQUIRE(now >= before);
        before = now;
    }
}

TEST_CASE("the grid lies on the sphere, with the meridians and parallels asked for")
{
    const BoundsSphere wide{{1.0f, 2.0f, 3.0f}, 200.0f};
    const auto lines = gridLines(wide, 36, 17, 72);

    REQUIRE(lines.size() == 36u + 17u);
    for (std::size_t l = 0; l < lines.size(); ++l) {
        // A meridian goes from pole to pole in half the segments; a parallel
        // goes all round.
        REQUIRE(lines[l].size() == (l < 36u ? 37u : 72u));
        for (const Vec3& point : lines[l]) {
            REQUIRE_THAT(length(point - wide.centre), WithinAbs(200.0, 1e-2));
        }
    }
    // Every meridian starts at the top pole and ends at the bottom one.
    REQUIRE_THAT(lines[0].front().y, WithinAbs(202.0, 1e-2));
    REQUIRE_THAT(lines[0].back().y, WithinAbs(-198.0, 1e-2));
}

TEST_CASE("the grid shows round the ship only, as strongly as the edge warns")
{
    using namespace exploration_edge;
    const Vec3 ship{0.0f, 0.0f, -190.0f};
    const Vec3 nearPoint{0.0f, 0.0f, -200.0f};       // 10 away
    const Vec3 farPoint{0.0f, 200.0f, 0.0f};         // far along the edge

    REQUIRE_THAT(gridOpacityAt(nearPoint, ship, 0.8f), WithinAbs(0.8, tolerance));
    REQUIRE(gridOpacityAt(farPoint, ship, 1.0f) == 0.0f);
    REQUIRE(gridOpacityAt(nearPoint, ship, 0.0f) == 0.0f);

    // Between the clear and the faded reach it fades.
    const Vec3 between = ship + Vec3{(clearReach + fadedReach) / 2.0f, 0.0f, 0.0f};
    REQUIRE_THAT(gridOpacityAt(between, ship, 1.0f), WithinAbs(0.5, tolerance));
}

TEST_CASE("the grid of the exploration edge is fine, its cells under 20 units across")
{
    using namespace exploration_edge;
    const BoundsSphere wide{{}, 200.0f};
    const auto lines = gridLines(wide, meridians, parallels, segmentsPerLine);

    // Across the equator, between two neighbouring meridians.
    const std::size_t middle = lines[0].size() / 2;
    REQUIRE(length(lines[0][middle] - lines[1][middle]) < 20.0f);
    // Between two neighbouring parallels, along a meridian.
    const std::size_t firstParallel = static_cast<std::size_t>(meridians);
    REQUIRE(length(lines[firstParallel][0] - lines[firstParallel + 1][0]) < 20.0f);
    // And each line stays round: its stretches are short too.
    REQUIRE(length(lines[0][middle] - lines[0][middle + 1]) < 10.0f);
}

TEST_CASE("the defence sphere's grid is as fine as the exploration edge's, on the sphere itself")
{
    const BoundsSphere defence{};
    const auto grid = gridLines(defence, defence_grid::meridians, defence_grid::parallels,
        defence_grid::segmentsPerLine);
    REQUIRE(grid.size() == static_cast<std::size_t>(defence_grid::meridians + defence_grid::parallels));
    for (const auto& line : grid) {
        for (const Vec3& point : line) {
            REQUIRE_THAT(length(point - defence.centre), Catch::Matchers::WithinAbs(defence.radius, 1e-3));
        }
    }
    REQUIRE(defence_grid::meridians == exploration_edge::meridians);
    REQUIRE(defence_grid::parallels == exploration_edge::parallels);
}
