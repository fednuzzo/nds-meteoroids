#include <catch2/catch_test_macros.hpp>

#include "game/debug_panel.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

DebugPanelData sampleData()
{
    DebugPanelData data;
    data.framesPerSecond = 60;
    data.cameraPosition = {12.34f, -4.0f, 7.5f};
    data.yawDegrees = 35.0f;
    data.pitchDegrees = -10.0f;
    data.distanceFromCentre = 15.0f;
    data.explorationRadius = 200.0f;
    data.mouseCaptured = true;
    return data;
}

bool contains(const std::vector<std::string>& lines, const std::string& wanted)
{
    return std::find(lines.begin(), lines.end(), wanted) != lines.end();
}

bool anyLineStartsWith(const std::vector<std::string>& lines, const std::string& start)
{
    return std::any_of(lines.begin(), lines.end(), [&](const std::string& line) {
        return line.rfind(start, 0) == 0;
    });
}

} // namespace

TEST_CASE("the panel shows the frame rate, position, gaze and distance")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());

    REQUIRE(lines[0] == "FPS 60");
    REQUIRE(lines[1] == "Posizione   x 12.3   y -4.0   z 7.5");
    REQUIRE(lines[2] == "Sguardo   imbardata 35.0°   beccheggio -10.0°");
    REQUIRE(lines[3] == "Distanza dal centro 15.0 su 200.0 (dentro l'area di difesa)");
}

TEST_CASE("the panel says when the ship is out of the defence area")
{
    DebugPanelData data = sampleData();
    data.distanceFromCentre = 123.4f;
    data.insideDefence = false;

    const std::vector<std::string> lines = debugPanelLines(data);

    REQUIRE(lines[3] == "Distanza dal centro 123.4 su 200.0 (fuori dall'area di difesa)");
}

TEST_CASE("the panel says whether the mouse is captured")
{
    DebugPanelData data = sampleData();
    REQUIRE(debugPanelLines(data)[4] == "Mouse catturato (Tab per liberarlo)");

    data.mouseCaptured = false;
    REQUIRE(debugPanelLines(data)[4] == "Mouse libero (Tab per catturarlo)");
}

TEST_CASE("a value that rounds to zero reads 0.0, never -0.0")
{
    DebugPanelData data = sampleData();
    data.cameraPosition = {-0.01f, 0.0f, -0.04f};

    REQUIRE(debugPanelLines(data)[1] == "Posizione   x 0.0   y 0.0   z 0.0");
}

TEST_CASE("the gaze is shown between -180 and 180 degrees however many turns")
{
    DebugPanelData data = sampleData();

    data.yawDegrees = 370.0f; // a full turn and 10 degrees more
    REQUIRE(debugPanelLines(data)[2] == "Sguardo   imbardata 10.0°   beccheggio -10.0°");

    data.yawDegrees = -190.0f;
    REQUIRE(debugPanelLines(data)[2] == "Sguardo   imbardata 170.0°   beccheggio -10.0°");
}

TEST_CASE("after the numbers, the panel lists every key of the scene")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());

    REQUIRE(contains(lines, ""));
    REQUIRE(anyLineStartsWith(lines, "W / S"));
    REQUIRE(anyLineStartsWith(lines, "A / D"));
    REQUIRE(anyLineStartsWith(lines, "E / Q"));
    REQUIRE(anyLineStartsWith(lines, "Mouse "));
    REQUIRE(anyLineStartsWith(lines, "Tab"));
    REQUIRE(anyLineStartsWith(lines, "Esc"));
    REQUIRE(anyLineStartsWith(lines, "Clic"));
    REQUIRE(anyLineStartsWith(lines, "Meteoroidi in volo 0, passati 0, distrutti 0"));
    REQUIRE(anyLineStartsWith(lines, "Scudo: carico"));
    REQUIRE(contains(lines, "Navetta distrutta 0 volte"));
    // The pause menu has taken Backspace's place.
    REQUIRE_FALSE(anyLineStartsWith(lines, "Backspace"));
}

TEST_CASE("the panel's numbers come from the scene")
{
    DebugScene scene;
    DebugSceneInput input;
    input.camera.forward = 1.0f;
    for (int frame = 0; frame < 60; ++frame) {
        scene.update(input, 1.0f / 60.0f); // a second towards -Z
    }

    const DebugPanelData data = debugPanelData(scene, 58);
    const float travelled = -scene.camera().position().z;

    REQUIRE(data.framesPerSecond == 58);
    REQUIRE(travelled > 5.0f);
    REQUIRE(data.cameraPosition.z == scene.camera().position().z);
    REQUIRE(data.distanceFromCentre > travelled - 1e-3f);
    REQUIRE(data.distanceFromCentre < travelled + 1e-3f);
    REQUIRE(data.explorationRadius == 200.0f);
    REQUIRE(data.insideDefence);
    REQUIRE(data.mouseCaptured);
}

TEST_CASE("the panel shows the state of the scene's time")
{
    DebugPanelData data = sampleData();
    data.sceneSeconds = 12.34f;

    REQUIRE(debugPanelLines(data)[5] == "Tempo: normale");
    REQUIRE(debugPanelLines(data)[6] == "Tempo della scena 12.3 s");

    data.timeSlowMotion = true;
    REQUIRE(debugPanelLines(data)[5] == "Tempo: rallentato ×0,25");

    data.timePaused = true; // paused wins over slow motion
    REQUIRE(debugPanelLines(data)[5] == "Tempo: in pausa");
}

TEST_CASE("the panel lists the keys of the scene's time")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());

    REQUIRE(anyLineStartsWith(lines, "Spazio"));
    REQUIRE(anyLineStartsWith(lines, "T "));
    REQUIRE(anyLineStartsWith(lines, "N "));
}

TEST_CASE("the panel lists R, and no longer the keys 1 to 4")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());

    REQUIRE(anyLineStartsWith(lines, "R "));
    // What is shown is now chosen in the options menu.
    REQUIRE_FALSE(anyLineStartsWith(lines, "1 "));
}

TEST_CASE("while the shield charges, the panel shows how far it has got")
{
    DebugPanelData data = sampleData();
    data.shieldCharge = 0.4f;
    REQUIRE(anyLineStartsWith(debugPanelLines(data), "Scudo: 40%"));
    data.shieldCharge = 0.0f;
    REQUIRE(anyLineStartsWith(debugPanelLines(data), "Scudo: 0%"));
    REQUIRE(contains(debugPanelLines(data), "Scudo: 0%"));
}

TEST_CASE("out of the defence area, the panel says the shield does not charge")
{
    DebugPanelData data = sampleData();
    data.insideDefence = false;
    data.shieldCharge = 0.4f;
    REQUIRE(contains(debugPanelLines(data),
        "Scudo: 40% (fuori dall'area di difesa, non si ricarica)"));
    // Fully charged, there is nothing to say.
    data.shieldCharge = 1.0f;
    REQUIRE(contains(debugPanelLines(data), "Scudo: carico"));
}

TEST_CASE("while the ship is gone, the panel says it is waiting to come back")
{
    DebugPanelData data = sampleData();
    data.shipDestroyed = 2;
    data.shipAlive = false;
    REQUIRE(contains(debugPanelLines(data), "Navetta distrutta 2 volte, in attesa del ritorno"));
}

TEST_CASE("the panel counts the impacts on the ground only where there is a world below")
{
    DebugPanelData data = sampleData();
    REQUIRE_FALSE(anyLineStartsWith(debugPanelLines(data), "Impatti"));
    data.impacts = 3;
    REQUIRE(contains(debugPanelLines(data), "Impatti al suolo 3"));
}
