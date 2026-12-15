#include <catch2/catch_test_macros.hpp>

#include "game/debug_scene.h"

#include <string>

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
