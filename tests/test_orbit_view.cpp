#include "orbit_view.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("the viewer's eye goes round the model, in front at first and on its right at 90 degrees")
{
    OrbitView view;
    view.yaw = 0.0f;
    view.pitch = 0.0f;
    view.distance = 2.0f;
    const Vec3 middle{1.0f, 2.0f, 3.0f};
    REQUIRE(length(view.eye(middle, 5.0f) - (middle + Vec3{0.0f, 0.0f, -10.0f})) < 1e-3f);
    view.turn(90.0f, 0.0f);
    REQUIRE(length(view.eye(middle, 5.0f) - (middle + Vec3{10.0f, 0.0f, 0.0f})) < 1e-3f);
}

TEST_CASE("the viewer never goes over the top, too near or too far")
{
    OrbitView view;
    view.turn(0.0f, 500.0f);
    REQUIRE(view.pitch == OrbitView::highestPitch);
    view.turn(0.0f, -500.0f);
    REQUIRE(view.pitch == -OrbitView::highestPitch);
    view.zoom(1000.0f);
    REQUIRE(view.distance == OrbitView::nearest);
    view.zoom(-1000.0f);
    REQUIRE(view.distance == OrbitView::farthest);
    for (int i = 0; i < 100; ++i) {
        view.turn(77.0f, 0.0f);
        REQUIRE(view.yaw >= -180.0f);
        REQUIRE(view.yaw <= 180.0f);
    }
}

TEST_CASE("a view written and read back is the same")
{
    OrbitView view;
    view.turn(-123.456f, 17.89f);
    view.zoom(2.5f);
    view.wires = true;
    view.sunBehind = true;
    view.inGame = true;
    REQUIRE(orbitViewFrom(toText(view)) == view);
    REQUIRE_FALSE(orbitViewFrom("").has_value());
    REQUIRE_FALSE(orbitViewFrom("35 20").has_value());
}

TEST_CASE("the grid suits the size of the model")
{
    REQUIRE(gridStepMetres(13.0f) == 1.0f);
    REQUIRE(gridStepMetres(200.0f) == 10.0f);
    REQUIRE(gridStepMetres(2000.0f) == 100.0f);
}
