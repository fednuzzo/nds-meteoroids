#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/home_arrow.h"

using Catch::Matchers::WithinAbs;

namespace {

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

TEST_CASE("the arrow points right, up or left on the screen, as the centre lies")
{
    const ViewPoint view = lookingAhead({});

    const ScreenDirection right = homeArrowDirection(view, {10.0f, 0.0f, -50.0f});
    REQUIRE_THAT(right.right, WithinAbs(1.0, 1e-5));
    REQUIRE_THAT(right.down, WithinAbs(0.0, 1e-5));

    const ScreenDirection up = homeArrowDirection(view, {0.0f, 30.0f, -5.0f});
    REQUIRE_THAT(up.right, WithinAbs(0.0, 1e-5));
    REQUIRE_THAT(up.down, WithinAbs(-1.0, 1e-5)); // up the screen

    // Behind and to the left: turn left.
    const ScreenDirection behindLeft = homeArrowDirection(view, {-20.0f, 0.0f, 80.0f});
    REQUIRE(behindLeft.right < -0.99f);
}

TEST_CASE("right behind, or right ahead, the arrow points down")
{
    const ViewPoint view = lookingAhead({0.0f, 0.0f, -120.0f});
    const ScreenDirection behind = homeArrowDirection(view, {0.0f, 0.0f, 0.0f});
    REQUIRE(behind.right == 0.0f);
    REQUIRE(behind.down == 1.0f);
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

TEST_CASE("the arrow and the distance show only out of the defence sphere")
{
    REQUIRE_FALSE(showHomeArrow(0.0f, 50.0f));
    REQUIRE_FALSE(showHomeArrow(50.0f, 50.0f));
    REQUIRE(showHomeArrow(50.5f, 50.0f));
    REQUIRE(homeDistanceText(123.4f) == "123");
    REQUIRE(homeDistanceText(199.6f) == "200");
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
