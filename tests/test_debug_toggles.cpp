#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/debug_scene.h"

using Catch::Matchers::WithinAbs;

namespace {

// The options menu's entries, in the order they are shown.
constexpr int boundsSphereEntry = 0;
constexpr int centreMarkerEntry = 1;
constexpr int infoPanelEntry = 2;
constexpr int distantStarsEntry = 3;

void press(DebugScene& scene, bool DebugSceneInput::*key)
{
    DebugSceneInput input;
    input.*key = true;
    scene.update(input, 0.0f);
}

void pressMenuKey(DebugScene& scene, bool MenuInput::*key)
{
    DebugSceneInput input;
    input.menu.*key = true;
    scene.update(input, 0.0f);
}

// Esc, down to "Opzioni", Enter: the options menu opens on its first entry.
void openOptions(DebugScene& scene)
{
    pressMenuKey(scene, &MenuInput::back);
    pressMenuKey(scene, &MenuInput::down);
    pressMenuKey(scene, &MenuInput::confirm);
}

// Into the options, switch one entry, then Esc twice: back to the pause
// menu, then back to the scene.
void switchOption(DebugScene& scene, int entry)
{
    openOptions(scene);
    for (int i = 0; i < entry; ++i) {
        pressMenuKey(scene, &MenuInput::down);
    }
    pressMenuKey(scene, &MenuInput::confirm);
    pressMenuKey(scene, &MenuInput::back); // back to the pause menu
    pressMenuKey(scene, &MenuInput::back); // back to the scene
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

TEST_CASE("a scene can start with the options given, such as the saved ones")
{
    DebugToggles saved;
    saved.infoPanel = false;

    const DebugScene scene(saved);
    REQUIRE(scene.toggles() == saved);
    REQUIRE(scene.optionsMenu().menu().entries()[infoPanelEntry]
        == "Pannello informazioni: OFF");
}

TEST_CASE("Opzioni in the pause menu opens the options, and Esc goes back to the pause")
{
    DebugScene scene;
    openOptions(scene);
    REQUIRE(scene.isOptionsMenuOpen());
    REQUIRE(scene.pauseMenu().isOpen());
    REQUIRE(scene.optionsMenu().menu().selectedIndex() == 0);

    pressMenuKey(scene, &MenuInput::back);
    REQUIRE_FALSE(scene.isOptionsMenuOpen());
    REQUIRE(scene.pauseMenu().isOpen());
}

TEST_CASE("with the options open, the scene still stands still")
{
    DebugScene scene;
    openOptions(scene);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    scene.update(forward, 1.0f);

    REQUIRE_THAT(scene.camera().position().z, WithinAbs(0.0, 1e-6));
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(0.0, 1e-6));
    REQUIRE_FALSE(scene.isMouseCaptured());
}

TEST_CASE("each option hides and shows its own thing, leaving the rest as it is")
{
    bool DebugToggles::*const options[] = {
        &DebugToggles::boundsSphere,
        &DebugToggles::centreMarker,
        &DebugToggles::infoPanel,
        &DebugToggles::distantStars,
    };
    const int entries[] = {
        boundsSphereEntry, centreMarkerEntry, infoPanelEntry, distantStarsEntry,
    };

    for (int i = 0; i < 4; ++i) {
        DebugScene scene;

        switchOption(scene, entries[i]);
        for (int j = 0; j < 4; ++j) {
            REQUIRE(scene.toggles().*options[j] == (i != j));
        }

        switchOption(scene, entries[i]);
        REQUIRE(everythingShown(scene));
    }
}

TEST_CASE("a hidden sphere still keeps the player inside")
{
    DebugScene scene;
    switchOption(scene, boundsSphereEntry);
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
    switchOption(scene, centreMarkerEntry);
    switchOption(scene, distantStarsEntry);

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
