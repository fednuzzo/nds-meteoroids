#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/debug_scene.h"

#include <string>

using Catch::Matchers::WithinAbs;

namespace {

DebugSceneInput pressTab()
{
    DebugSceneInput input;
    input.toggleMouse = true;
    return input;
}

} // namespace

TEST_CASE("the debug scene says what it is")
{
    REQUIRE(std::string(DebugScene::labelText) == "SCENA DI DEBUG");
}

TEST_CASE("the mouse starts captured in the debug scene")
{
    const DebugScene scene;
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("Tab releases the mouse and Tab again captures it")
{
    DebugScene scene;

    scene.update(pressTab(), 0.0f);
    REQUIRE_FALSE(scene.isMouseCaptured());

    scene.update(pressTab(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("with the mouse captured, moving it turns the camera")
{
    DebugScene scene;
    DebugSceneInput input;
    input.camera.lookRight = 100.0f;

    scene.update(input, 0.0f);

    REQUIRE(scene.camera().yaw() > 0.0f);
}

TEST_CASE("with the mouse released, the camera does not turn but still moves")
{
    DebugScene scene;
    scene.update(pressTab(), 0.0f);

    DebugSceneInput input;
    input.camera.lookRight = 100.0f;
    input.camera.lookUp = 100.0f;
    input.camera.forward = 1.0f;
    scene.update(input, 1.0f);

    REQUIRE(scene.camera().yaw() == 0.0f);
    REQUIRE(scene.camera().pitch() == 0.0f);
    REQUIRE(scene.camera().position().z < 0.0f);
}

TEST_CASE("the player cannot fly out of the boundary sphere")
{
    DebugScene scene;
    const float limit = scene.bounds().radius - BoundsSphere::edgeMargin;

    // Fly forward, then diagonally up and right, for much longer than it
    // takes to reach the edge, one frame at a time.
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    DebugSceneInput diagonal;
    diagonal.camera.forward = 1.0f;
    diagonal.camera.right = 1.0f;
    diagonal.camera.up = 1.0f;

    for (int frame = 0; frame < 60 * 20; ++frame) {
        scene.update(frame < 60 * 10 ? forward : diagonal, 1.0f / 60.0f);
        REQUIRE(length(scene.camera().position()) <= limit + 1e-3f);
    }

    // After all that pushing, the player is on the edge, not stuck inside.
    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(limit, 1e-2));
}

TEST_CASE("Space, T and N control the scene's time")
{
    DebugScene scene;

    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    REQUIRE(scene.clock().isPaused());

    DebugSceneInput t;
    t.toggleSlowMotion = true;
    scene.update(t, 0.0f);
    REQUIRE(scene.clock().isSlowMotion());

    DebugSceneInput n;
    n.stepFrame = true;
    scene.update(n, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(SceneClock::stepSeconds, 1e-6));
}

TEST_CASE("the camera still moves while the scene's time is paused")
{
    DebugScene scene;
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    scene.update(forward, 1.0f);

    REQUIRE(scene.camera().position().z < -9.9f);
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
}
