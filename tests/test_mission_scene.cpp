#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/mission_scene.h"

#include <cmath>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

MissionScene tutorialScene(Difficulty difficulty = Difficulty::Normal)
{
    MissionScene scene;
    scene.start(tutorialMission({}, Difficulty::Normal), difficulty);
    return scene;
}

MissionSceneInput pressEsc()
{
    MissionSceneInput input;
    input.menu.back = true;
    return input;
}

MissionSceneInput press(bool MenuInput::*key)
{
    MissionSceneInput input;
    input.menu.*key = true;
    return input;
}

void turnRight(MissionScene& scene, float radians)
{
    MissionSceneInput input;
    input.camera.lookRight = radians / FreeCamera::lookSensitivity;
    scene.update(input, 0.0f);
}

void wait(MissionScene& scene, float seconds)
{
    const float frame = 1.0f / 60.0f;
    for (float passed = 0.0f; passed < seconds; passed += frame) {
        scene.update(MissionSceneInput{}, frame);
    }
}

// Turns the player at once to look at `target`, as near as the camera can.
void lookAt(MissionScene& scene, Vec3 target)
{
    const FreeCamera& camera = scene.flight().camera();
    const Vec3 to = normalized(target - camera.position());
    float turn = std::atan2(to.x, -to.z) - camera.yaw();
    turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
    MissionSceneInput input;
    input.camera.lookRight = turn / FreeCamera::lookSensitivity;
    input.camera.lookUp = (std::asin(to.y) - camera.pitch()) / FreeCamera::lookSensitivity;
    scene.update(input, 0.0f);
}

} // namespace

TEST_CASE("a mission starts the tutorial on Guardati intorno, at the campaign's level")
{
    const MissionScene scene = tutorialScene(Difficulty::Hard);
    REQUIRE(scene.difficulty() == Difficulty::Hard);
    REQUIRE(scene.objective().name == "Guardati intorno");
    REQUIRE(scene.objective().total == 4);
    REQUIRE(scene.flight().buoys().buoys().size() == 4);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("a mission shows everything but the defence sphere's circles, the centre marker and the panel")
{
    const DebugToggles shown = MissionScene::shown();
    REQUIRE_FALSE(shown.boundsSphere);
    REQUIRE_FALSE(shown.centreMarker);
    REQUIRE_FALSE(shown.infoPanel);
    REQUIRE(shown.distantStars);
    REQUIRE(shown.sun);
    REQUIRE(shown.planets);
    REQUIRE(shown.ship);
    REQUIRE(shown.aim);
    REQUIRE(shown.buoys);
    REQUIRE_FALSE(shown.wind); // still tried out in the debug scene
}

TEST_CASE("in the mission the ship only looks round, and finding a buoy moves the counter")
{
    MissionScene scene = tutorialScene();
    MissionSceneInput input;
    input.camera.forward = 1.0f;
    input.fire = true;
    for (int i = 0; i < 60; ++i) {
        scene.update(input, 1.0f / 60.0f);
    }
    REQUIRE_THAT(length(scene.flight().camera().position()), WithinAbs(0.0f, 1e-5));
    REQUIRE(scene.flight().lasers().inFlight().empty());

    turnRight(scene, std::numbers::pi_v<float> / 2.0f);
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 1);
}

TEST_CASE("Esc opens the pause menu, and the mission stands still under it")
{
    MissionScene scene = tutorialScene();
    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.pauseMenu().isOpen());
    REQUIRE_FALSE(scene.isMouseCaptured());

    const float before = scene.flight().elapsedSeconds();
    MissionSceneInput turning;
    turning.camera.lookRight = 500.0f;
    scene.update(turning, 1.0f);
    REQUIRE_THAT(scene.flight().elapsedSeconds(), WithinAbs(before, 1e-6));
    REQUIRE_THAT(scene.flight().camera().yaw(), WithinAbs(0.0f, 1e-6));

    // Esc again (or Continua) goes on.
    scene.update(pressEsc(), 0.0f);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
}

TEST_CASE("Opzioni and Torna al titolo in the pause menu ask the game for them")
{
    MissionScene scene = tutorialScene();
    scene.update(pressEsc(), 0.0f);
    scene.update(press(&MenuInput::down), 0.0f);
    REQUIRE(scene.update(press(&MenuInput::confirm), 0.0f) == MissionSceneRequest::OpenOptions);

    MissionScene other = tutorialScene();
    other.update(pressEsc(), 0.0f);
    other.update(press(&MenuInput::down), 0.0f);
    other.update(press(&MenuInput::down), 0.0f);
    REQUIRE(other.update(press(&MenuInput::confirm), 0.0f) == MissionSceneRequest::BackToTitle);
}

TEST_CASE("starting a mission again begins from the start")
{
    MissionScene scene = tutorialScene();
    turnRight(scene, std::numbers::pi_v<float> / 2.0f);
    wait(scene, 1.2f);
    scene.update(pressEsc(), 0.0f);

    scene.start(tutorialMission({}, Difficulty::Normal), Difficulty::Easy);
    REQUIRE(scene.objective().done == 0);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
    REQUIRE_THAT(scene.flight().camera().yaw(), WithinAbs(0.0f, 1e-6));
}

TEST_CASE("once the four buoys are found and Completato has shown, Muoviti starts where the ship is")
{
    MissionScene scene = tutorialScene();
    const std::vector<Vec3> buoys = scene.flight().missionDirector()->current().buoyPositions;
    for (const Vec3& buoy : buoys) {
        lookAt(scene, buoy);
        wait(scene, 1.2f);
    }
    REQUIRE(scene.objective().done == 4);
    REQUIRE(scene.objective().completed);

    wait(scene, mission::completedSeconds + 0.1f);
    REQUIRE(scene.objective().name == "Muoviti");
    REQUIRE(scene.objective().done == 0);
    REQUIRE(scene.objective().total == 3);
    REQUIRE(scene.flight().rings().size() == 3);
    REQUIRE_THAT(length(scene.flight().camera().position()), WithinAbs(0.0f, 1e-5));

    // Now the ship moves.
    MissionSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int i = 0; i < 30; ++i) {
        scene.update(forward, 1.0f / 60.0f);
    }
    REQUIRE(length(scene.flight().camera().position()) > 0.5f);
}

TEST_CASE("once the last micro mission's Completato has shown, the scene asks for the debriefing")
{
    MicroMission last;
    last.name = "Ultima";
    MissionScene scene;
    scene.start(Mission{"Prova", {last}}, Difficulty::Normal);
    REQUIRE(scene.update(MissionSceneInput{}, 0.0f) == MissionSceneRequest::None);
    wait(scene, mission::completedSeconds - 0.1f);
    REQUIRE(scene.update(MissionSceneInput{}, 0.0f) == MissionSceneRequest::None);
    wait(scene, 0.2f);
    REQUIRE(scene.update(MissionSceneInput{}, 0.0f) == MissionSceneRequest::Completed);
}

TEST_CASE("the tutorial in the mission scene does not ask for the debriefing while it is under way")
{
    MissionScene scene = tutorialScene();
    for (int frame = 0; frame < 600; ++frame) {
        REQUIRE(scene.update(MissionSceneInput{}, 1.0f / 60.0f) == MissionSceneRequest::None);
    }
}
