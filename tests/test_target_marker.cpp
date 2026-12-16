#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

#include "game/bounds_sphere.h"
#include "game/target_marker.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr float fov = 60.0f;    // vertical, in degrees
constexpr float aspect = 16.0f / 9.0f;

// Looking down -Z, upright, from `eye`.
ViewPoint lookingAhead(Vec3 eye)
{
    ViewPoint view;
    view.eye = eye;
    view.forward = {0.0f, 0.0f, -1.0f};
    view.up = {0.0f, 1.0f, 0.0f};
    return view;
}

} // namespace

TEST_CASE("a target straight ahead is in view, marked in the middle of the screen")
{
    const TargetMarker marker = targetMarker(lookingAhead({}), {0.0f, 0.0f, -100.0f}, fov, aspect);
    REQUIRE(marker.inView);
    REQUIRE_THAT(marker.across, WithinAbs(0.5, 1e-5));
    REQUIRE_THAT(marker.down, WithinAbs(0.5, 1e-5));
    REQUIRE_THAT(marker.distance, WithinAbs(100.0, 1e-3));
}

TEST_CASE("a target a little up and right is marked up and right of the middle, and stays put")
{
    // As long as the view does not turn, the marker stays where the target is.
    const ViewPoint view = lookingAhead({});
    const TargetMarker first = targetMarker(view, {20.0f, 10.0f, -100.0f}, fov, aspect);
    const TargetMarker again = targetMarker(view, {20.0f, 10.0f, -100.0f}, fov, aspect);
    REQUIRE(first.inView);
    REQUIRE(first.across > 0.5f);
    REQUIRE(first.down < 0.5f);
    REQUIRE(first.across == again.across);
    REQUIRE(first.down == again.down);

    // Up by a quarter of the half-height: a quarter of the way to the top.
    const float quarterUp = 0.25f * std::tan(0.5f * fov * 3.14159265f / 180.0f) * 100.0f;
    const TargetMarker up = targetMarker(view, {0.0f, quarterUp, -100.0f}, fov, aspect);
    REQUIRE_THAT(up.down, WithinAbs(0.5 - 0.125, 1e-4));
}

TEST_CASE("a target off to a side, near the edge or behind, is out of view: the arrow shows the way")
{
    const ViewPoint view = lookingAhead({});

    // Ahead but far to the right, beyond the edge of the view.
    const TargetMarker right = targetMarker(view, {300.0f, 0.0f, -100.0f}, fov, aspect);
    REQUIRE_FALSE(right.inView);
    REQUIRE_THAT(right.arrow.right, WithinAbs(1.0, 1e-5));

    // Just inside the edge still counts as out, so the marker is never cut.
    const float halfHeight = std::tan(0.5f * fov * 3.14159265f / 180.0f);
    const float nearTop = 0.95f * halfHeight * 100.0f;
    REQUIRE_FALSE(targetMarker(view, {0.0f, nearTop, -100.0f}, fov, aspect).inView);

    // Behind and to the left: turn left.
    const TargetMarker behind = targetMarker(view, {-20.0f, 0.0f, 80.0f}, fov, aspect);
    REQUIRE_FALSE(behind.inView);
    REQUIRE(behind.arrow.right < -0.99f);
    REQUIRE_THAT(behind.distance, WithinAbs(std::sqrt(20.0 * 20.0 + 80.0 * 80.0), 1e-3));
}

TEST_CASE("right behind, the arrow points down")
{
    const TargetMarker marker = targetMarker(lookingAhead({0.0f, 0.0f, -120.0f}), {}, fov, aspect);
    REQUIRE_FALSE(marker.inView);
    REQUIRE(marker.arrow.right == 0.0f);
    REQUIRE(marker.arrow.down == 1.0f);
}

TEST_CASE("the arrow's direction is always of length 1")
{
    ViewPoint view = lookingAhead({30.0f, -40.0f, 100.0f});
    view.forward = normalized(Vec3{1.0f, 0.2f, -0.5f});
    const Vec3 targets[] = {{0.0f, 0.0f, 0.0f}, {300.0f, 10.0f, 0.0f}, {-5.0f, 90.0f, 40.0f}};
    for (const Vec3& target : targets) {
        const ScreenDirection d = homeArrowDirection(view, target);
        REQUIRE_THAT(d.right * d.right + d.down * d.down, WithinAbs(1.0, 1e-4));
    }
}

TEST_CASE("the distance is written in whole units, and the marker is a diamond round the target")
{
    REQUIRE(targetDistanceText(123.4f) == "123");
    REQUIRE(targetDistanceText(199.6f) == "200");

    const auto corners = targetMarkerCorners();
    REQUIRE(corners[0].down < 0.0f);  // top
    REQUIRE(corners[1].right > 0.0f); // right
    REQUIRE(corners[2].down > 0.0f);  // bottom
    REQUIRE(corners[3].right < 0.0f); // left
}

TEST_CASE("the defence sphere is drawn bolder the farther the ship is, boldest at the edge")
{
    REQUIRE(defenceSphereEmphasis(20.0f, 50.0f, 200.0f) == 0.0f);
    REQUIRE(defenceSphereEmphasis(50.0f, 50.0f, 200.0f) == 0.0f);
    REQUIRE_THAT(defenceSphereEmphasis(125.0f, 50.0f, 200.0f), WithinAbs(0.5, 1e-6));
    REQUIRE(defenceSphereEmphasis(200.0f, 50.0f, 200.0f) == 1.0f);

    REQUIRE(extraRingsFor(0.0f) == 0);
    REQUIRE(extraRingsFor(0.5f) == 1);
    REQUIRE(extraRingsFor(1.0f) == defence_sphere_look::mostExtraRings);
}
