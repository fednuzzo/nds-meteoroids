#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/free_camera.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr double tolerance = 1e-4;
constexpr float halfPi = 1.5707963f;

void requireNear(Vec3 actual, Vec3 expected)
{
    REQUIRE_THAT(actual.x, WithinAbs(expected.x, tolerance));
    REQUIRE_THAT(actual.y, WithinAbs(expected.y, tolerance));
    REQUIRE_THAT(actual.z, WithinAbs(expected.z, tolerance));
}

// Mouse movement, in pixels, that turns the camera by `radians`.
float pixelsFor(float radians)
{
    return radians / FreeCamera::lookSensitivity;
}

} // namespace

TEST_CASE("the camera starts at the centre looking towards -Z")
{
    const FreeCamera camera;
    requireNear(camera.position(), {0.0f, 0.0f, 0.0f});
    requireNear(camera.forward(), {0.0f, 0.0f, -1.0f});
    requireNear(camera.right(), {1.0f, 0.0f, 0.0f});
}

TEST_CASE("W moves the camera forward where it looks")
{
    FreeCamera camera;
    CameraInput input;
    input.forward = 1.0f;

    camera.update(input, 1.0f);

    requireNear(camera.position(), {0.0f, 0.0f, -FreeCamera::moveSpeed});
}

TEST_CASE("S moves the camera back")
{
    FreeCamera camera;
    CameraInput input;
    input.forward = -1.0f;

    camera.update(input, 1.0f);

    requireNear(camera.position(), {0.0f, 0.0f, FreeCamera::moveSpeed});
}

TEST_CASE("D and A move the camera sideways")
{
    FreeCamera camera;
    CameraInput right;
    right.right = 1.0f;
    camera.update(right, 1.0f);
    requireNear(camera.position(), {FreeCamera::moveSpeed, 0.0f, 0.0f});

    CameraInput left;
    left.right = -1.0f;
    camera.update(left, 2.0f);
    requireNear(camera.position(), {-FreeCamera::moveSpeed, 0.0f, 0.0f});
}

TEST_CASE("E and Q move the camera up and down")
{
    FreeCamera camera;
    CameraInput up;
    up.up = 1.0f;
    camera.update(up, 1.0f);
    requireNear(camera.position(), {0.0f, FreeCamera::moveSpeed, 0.0f});

    CameraInput down;
    down.up = -1.0f;
    camera.update(down, 1.0f);
    requireNear(camera.position(), {0.0f, 0.0f, 0.0f});
}

TEST_CASE("the distance travelled follows the time that passed")
{
    FreeCamera camera;
    CameraInput input;
    input.forward = 1.0f;

    camera.update(input, 0.5f);

    requireNear(camera.position(), {0.0f, 0.0f, -FreeCamera::moveSpeed / 2.0f});
}

TEST_CASE("moving in two directions at once is not faster")
{
    FreeCamera camera;
    CameraInput input;
    input.forward = 1.0f;
    input.right = 1.0f;

    camera.update(input, 1.0f);

    REQUIRE_THAT(length(camera.position()), WithinAbs(FreeCamera::moveSpeed, tolerance));
}

TEST_CASE("moving the mouse to the right turns the camera to the right")
{
    FreeCamera camera;
    CameraInput input;
    input.lookRight = pixelsFor(halfPi);

    camera.update(input, 0.0f);

    // A quarter turn to the right: it now looks where its right used to be.
    requireNear(camera.forward(), {1.0f, 0.0f, 0.0f});
}

TEST_CASE("moving the mouse up makes the camera look up")
{
    FreeCamera camera;
    CameraInput input;
    input.lookUp = pixelsFor(0.5f);

    camera.update(input, 0.0f);

    REQUIRE(camera.forward().y > 0.0f);
    REQUIRE_THAT(camera.pitch(), WithinAbs(0.5, tolerance));
}

TEST_CASE("the camera never looks further up or down than 89 degrees")
{
    FreeCamera camera;
    CameraInput farUp;
    farUp.lookUp = pixelsFor(10.0f);
    camera.update(farUp, 0.0f);
    REQUIRE_THAT(camera.pitch(), WithinAbs(FreeCamera::maxPitch, tolerance));

    CameraInput farDown;
    farDown.lookUp = -pixelsFor(20.0f);
    camera.update(farDown, 0.0f);
    REQUIRE_THAT(camera.pitch(), WithinAbs(-FreeCamera::maxPitch, tolerance));
}

TEST_CASE("looking up, W flies upwards along the gaze")
{
    FreeCamera camera;
    CameraInput look;
    look.lookUp = pixelsFor(0.5f);
    camera.update(look, 0.0f);

    CameraInput move;
    move.forward = 1.0f;
    camera.update(move, 1.0f);

    REQUIRE(camera.position().y > 0.0f);
    REQUIRE_THAT(length(camera.position()), WithinAbs(FreeCamera::moveSpeed, tolerance));
}
