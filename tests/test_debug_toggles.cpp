#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/debug_scene.h"

using Catch::Matchers::WithinAbs;

namespace {

void press(DebugScene& scene, bool DebugSceneInput::*key)
{
    DebugSceneInput input;
    input.*key = true;
    scene.update(input, 0.0f);
}

bool everythingShown(const DebugScene& scene)
{
    const DebugToggles& toggles = scene.toggles();
    return toggles.boundsSphere && toggles.centreMarker && toggles.infoPanel
        && toggles.distantStars;
}

} // namespace

TEST_CASE("everything is shown when the debug scene starts")
{
    const DebugScene scene;
    REQUIRE(everythingShown(scene));
}

TEST_CASE("1 hides and shows the sphere, leaving the rest as it is")
{
    DebugScene scene;

    press(scene, &DebugSceneInput::toggleBoundsSphere);
    REQUIRE_FALSE(scene.toggles().boundsSphere);
    REQUIRE(scene.toggles().centreMarker);
    REQUIRE(scene.toggles().infoPanel);

    press(scene, &DebugSceneInput::toggleBoundsSphere);
    REQUIRE(everythingShown(scene));
}

TEST_CASE("2 hides and shows the centre marker, leaving the rest as it is")
{
    DebugScene scene;

    press(scene, &DebugSceneInput::toggleCentreMarker);
    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE_FALSE(scene.toggles().centreMarker);
    REQUIRE(scene.toggles().infoPanel);

    press(scene, &DebugSceneInput::toggleCentreMarker);
    REQUIRE(everythingShown(scene));
}

TEST_CASE("3 hides and shows the info panel, leaving the rest as it is")
{
    DebugScene scene;

    press(scene, &DebugSceneInput::toggleInfoPanel);
    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE(scene.toggles().centreMarker);
    REQUIRE_FALSE(scene.toggles().infoPanel);

    press(scene, &DebugSceneInput::toggleInfoPanel);
    REQUIRE(everythingShown(scene));
}

TEST_CASE("a hidden sphere still keeps the player inside")
{
    DebugScene scene;
    press(scene, &DebugSceneInput::toggleBoundsSphere);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60 * 10; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
    }

    const float limit = scene.bounds().radius - BoundsSphere::edgeMargin;
    REQUIRE(length(scene.camera().position()) <= limit + 1e-3f);
}

TEST_CASE("R puts the scene back as it was on entering")
{
    DebugScene scene;

    // Turn, fly to the edge, stop and slow the time, hide everything.
    DebugSceneInput turnAndFly;
    turnAndFly.camera.lookRight = 300.0f;
    turnAndFly.camera.lookUp = 100.0f;
    scene.update(turnAndFly, 0.0f);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60 * 10; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
    }
    press(scene, &DebugSceneInput::toggleSlowMotion);
    press(scene, &DebugSceneInput::togglePause);
    press(scene, &DebugSceneInput::toggleBoundsSphere);
    press(scene, &DebugSceneInput::toggleCentreMarker);
    press(scene, &DebugSceneInput::toggleInfoPanel);

    press(scene, &DebugSceneInput::reset);

    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(0.0, 1e-6));
    REQUIRE(scene.camera().yaw() == 0.0f);
    REQUIRE(scene.camera().pitch() == 0.0f);
    REQUIRE_FALSE(scene.clock().isPaused());
    REQUIRE_FALSE(scene.clock().isSlowMotion());
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
    REQUIRE(everythingShown(scene));
}

TEST_CASE("R leaves the mouse as it is")
{
    DebugScene scene;
    press(scene, &DebugSceneInput::toggleMouse); // release it

    press(scene, &DebugSceneInput::reset);

    REQUIRE_FALSE(scene.isMouseCaptured());
}

TEST_CASE("4 hides and shows the distant stars, and R brings them back")
{
    DebugScene scene;
    REQUIRE(scene.toggles().distantStars);

    press(scene, &DebugSceneInput::toggleDistantStars);
    REQUIRE_FALSE(scene.toggles().distantStars);
    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE(scene.toggles().centreMarker);
    REQUIRE(scene.toggles().infoPanel);

    press(scene, &DebugSceneInput::reset);
    REQUIRE(scene.toggles().distantStars);
}

TEST_CASE("the debug scene's sky lies far beyond the boundary sphere")
{
    const DebugScene scene;

    REQUIRE(scene.distantStars().size() == DebugScene::distantStarCount);
    for (const DistantStar& star : scene.distantStars()) {
        REQUIRE_THAT(length(star.position - scene.bounds().centre),
            WithinAbs(DebugScene::distantStarRadius, 1e-3));
    }
    REQUIRE(DebugScene::distantStarRadius > scene.bounds().radius);
}
