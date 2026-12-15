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
        && toggles.distantStars && toggles.sun;
}

// What the options hand over when one of them is switched off.
DebugToggles withOff(bool DebugToggles::*option)
{
    DebugToggles toggles;
    toggles.*option = false;
    return toggles;
}

} // namespace

TEST_CASE("everything is shown when the debug scene starts")
{
    const DebugScene scene;
    REQUIRE(everythingShown(scene));
}

TEST_CASE("a scene can start with the options given, such as the saved ones")
{
    DebugToggles saved;
    saved.infoPanel = false;

    const DebugScene scene(saved);
    REQUIRE(scene.toggles() == saved);
}

TEST_CASE("the scene shows what the options handed over say, one thing at a time")
{
    bool DebugToggles::*const options[] = {
        &DebugToggles::boundsSphere,
        &DebugToggles::centreMarker,
        &DebugToggles::infoPanel,
        &DebugToggles::distantStars,
        &DebugToggles::sun,
    };

    for (int i = 0; i < 5; ++i) {
        DebugScene scene;

        scene.setToggles(withOff(options[i]));
        for (int j = 0; j < 5; ++j) {
            REQUIRE(scene.toggles().*options[j] == (i != j));
        }

        scene.setToggles(DebugToggles{});
        REQUIRE(everythingShown(scene));
    }
}

TEST_CASE("a hidden sphere still keeps the player inside")
{
    DebugScene scene;
    scene.setToggles(withOff(&DebugToggles::boundsSphere));
    REQUIRE_FALSE(scene.toggles().boundsSphere);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60 * 10; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
    }

    const float limit = scene.bounds().radius - BoundsSphere::edgeMargin;
    REQUIRE(length(scene.camera().position()) <= limit + 1e-3f);
}

TEST_CASE("R puts camera and time back as they were on entering")
{
    DebugScene scene;

    // Turn, fly to the edge, stop and slow the time.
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

    press(scene, &DebugSceneInput::reset);

    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(0.0, 1e-6));
    REQUIRE(scene.camera().yaw() == 0.0f);
    REQUIRE(scene.camera().pitch() == 0.0f);
    REQUIRE_FALSE(scene.clock().isPaused());
    REQUIRE_FALSE(scene.clock().isSlowMotion());
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
}

TEST_CASE("R leaves the options as they are")
{
    DebugScene scene;
    DebugToggles options;
    options.centreMarker = false;
    options.distantStars = false;
    scene.setToggles(options);

    press(scene, &DebugSceneInput::reset);

    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE_FALSE(scene.toggles().centreMarker);
    REQUIRE(scene.toggles().infoPanel);
    REQUIRE_FALSE(scene.toggles().distantStars);
}

TEST_CASE("R leaves the mouse as it is")
{
    DebugScene scene;
    press(scene, &DebugSceneInput::toggleMouse); // release it

    press(scene, &DebugSceneInput::reset);

    REQUIRE_FALSE(scene.isMouseCaptured());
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

TEST_CASE("the sun stands beyond where the planets will be, and before the stars")
{
    const DebugScene scene;
    const float sunDistance = length(scene.light().sunPosition - scene.bounds().centre);

    REQUIRE_THAT(sunDistance, WithinAbs(DebugScene::sunDistance, 1e-2));
    REQUIRE(sunDistance > 300.0f); // the farthest planets
    REQUIRE(sunDistance + DebugScene::sunRadius < DebugScene::distantStarRadius);
}

TEST_CASE("the sun is up and to the right of where the player first looks")
{
    const DebugScene scene;
    const Vec3 sun = scene.light().sunPosition;

    REQUIRE(sun.x > 0.0f); // right
    REQUIRE(sun.y > 0.0f); // up
    REQUIRE(sun.z < 0.0f); // ahead: the camera first looks towards -Z
}

TEST_CASE("hiding the sun keeps its light")
{
    DebugScene scene;
    const SceneLight before = scene.light();
    scene.setToggles(withOff(&DebugToggles::sun));

    REQUIRE(scene.light().sunPosition.x == before.sunPosition.x);
    REQUIRE(scene.light().intensity == before.intensity);
}

TEST_CASE("the scene's planets, one of each kind, lie between the boundary sphere and the sun")
{
    const DebugScene scene;
    REQUIRE(scene.planets().size() == 4);
    for (const Planet& planet : scene.planets()) {
        const float distance = length(planet.centre - scene.bounds().centre);
        REQUIRE(distance >= 120.0f);
        REQUIRE(distance <= 300.0f);
        REQUIRE(distance - planet.radius > scene.bounds().radius);
    }
}
