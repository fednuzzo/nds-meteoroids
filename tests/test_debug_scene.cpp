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
    for (int frame = 0; frame < 60; ++frame) {
        scene.update(forward, 1.0f / 60.0f); // a second, speeding up
    }

    REQUIRE(scene.camera().position().z < -5.0f);
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
}

namespace {

DebugSceneInput pressEsc()
{
    DebugSceneInput input;
    input.menu.back = true;
    return input;
}

DebugSceneInput pressEnter()
{
    DebugSceneInput input;
    input.menu.confirm = true;
    return input;
}

DebugSceneInput pressDown()
{
    DebugSceneInput input;
    input.menu.down = true;
    return input;
}

} // namespace

TEST_CASE("Esc opens the pause menu, and Esc again closes it")
{
    DebugScene scene;
    REQUIRE_FALSE(scene.pauseMenu().isOpen());

    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.pauseMenu().isOpen());

    scene.update(pressEsc(), 0.0f);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
}

TEST_CASE("with the pause menu open, the scene's time stands still")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(1.0, 1e-6));

    scene.update(pressEsc(), 1.0f); // the frame Esc is pressed counts too
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(1.0, 1e-6));
    // The pause of Space is not touched.
    REQUIRE_FALSE(scene.clock().isPaused());

    scene.update(pressEnter(), 1.0f); // Continua
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(2.0, 1e-6));
}

TEST_CASE("Continua leaves a pause of Space as it was")
{
    DebugScene scene;
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    REQUIRE(scene.clock().isPaused());

    scene.update(pressEsc(), 0.0f);
    scene.update(pressEnter(), 0.0f); // Continua
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
    REQUIRE(scene.clock().isPaused());

    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(0.0, 1e-6));
}

TEST_CASE("with the pause menu open, the camera and the test tools do nothing")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);

    DebugSceneInput everything;
    everything.camera.forward = 1.0f;
    everything.camera.lookRight = 100.0f;
    everything.toggleMouse = true;
    everything.togglePause = true;
    everything.toggleSlowMotion = true;
    everything.stepFrame = true;
    everything.reset = true;
    scene.update(everything, 1.0f);

    REQUIRE_THAT(scene.camera().position().z, WithinAbs(0.0, 1e-6));
    REQUIRE_THAT(scene.camera().yaw(), WithinAbs(0.0, 1e-6));
    REQUIRE_FALSE(scene.clock().isPaused());
    REQUIRE_FALSE(scene.clock().isSlowMotion());
    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE(scene.pauseMenu().isOpen());

    // Tab was ignored too: the mouse is captured again once the menu closes.
    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("the mouse is free while the pause menu is open")
{
    DebugScene scene;
    REQUIRE(scene.isMouseCaptured());

    scene.update(pressEsc(), 0.0f);
    REQUIRE_FALSE(scene.isMouseCaptured());

    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("in the debug scene, Torna al titolo asks the game for the title")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);
    scene.update(pressDown(), 0.0f);
    scene.update(pressDown(), 0.0f);

    REQUIRE(scene.update(pressEnter(), 0.0f) == DebugSceneRequest::BackToTitle);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
}

TEST_CASE("Opzioni asks the game for the options, and the pause menu stays open under them")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);
    scene.update(pressDown(), 0.0f);

    REQUIRE(scene.update(pressEnter(), 0.0f) == DebugSceneRequest::OpenOptions);
    REQUIRE(scene.pauseMenu().isOpen());
    REQUIRE_FALSE(scene.isMouseCaptured());
}

TEST_CASE("without the pause menu, the scene never asks for the title")
{
    DebugScene scene;
    REQUIRE(scene.update(pressEnter(), 1.0f) == DebugSceneRequest::None);
    REQUIRE(scene.update(DebugSceneInput{}, 1.0f) == DebugSceneRequest::None);
}

TEST_CASE("a left click fires a pair of lasers, which follow the scene's time")
{
    DebugScene scene;
    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().size() == 2);

    // Paused, they stand still.
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    const Vec3 before = scene.lasers().inFlight()[0].head;
    scene.update(DebugSceneInput{}, 0.5f);
    REQUIRE(scene.lasers().inFlight()[0].head == before);

    // R takes them away.
    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.lasers().inFlight().empty());
}

TEST_CASE("with the mouse free, a click does not fire")
{
    DebugScene scene;
    DebugSceneInput tab;
    tab.toggleMouse = true;
    scene.update(tab, 0.0f);

    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().empty());
}

TEST_CASE("the ship fires again after a third of a second, with its first pair still flying")
{
    DebugScene scene;
    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    scene.update(click, 1.0f / 60.0f); // too soon: the same pair flies on
    REQUIRE(scene.lasers().inFlight().size() == 2);

    for (int frame = 0; frame < 20; ++frame) {
        scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    }
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().size() == 4);
}

TEST_CASE("the debug scene shows one meteoroid of each size ahead of the start, turning with the scene's time")
{
    DebugScene scene;
    const std::vector<Meteoroid>& meteoroids = scene.meteoroids();
    REQUIRE(meteoroids.size() == static_cast<std::size_t>(meteoroidSizeCount));
    for (std::size_t i = 0; i < meteoroids.size(); ++i) {
        REQUIRE(meteoroids[i].size == static_cast<MeteoroidSize>(i));
        REQUIRE(meteoroids[i].position.z < -20.0f); // ahead, towards -Z
        if (i > 0) {
            // In a row from left to right, never overlapping.
            const float apart = meteoroids[i].position.x - meteoroids[i - 1].position.x;
            REQUIRE(apart > radiusOf(meteoroids[i].size) + radiusOf(meteoroids[i - 1].size));
        }
    }

    const float before = meteoroids[0].spinAngle;
    scene.update(DebugSceneInput{}, 0.5f);
    REQUIRE(scene.meteoroids()[0].spinAngle != before);

    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    const float paused = scene.meteoroids()[0].spinAngle;
    scene.update(DebugSceneInput{}, 0.5f);
    REQUIRE(scene.meteoroids()[0].spinAngle == paused);
}
