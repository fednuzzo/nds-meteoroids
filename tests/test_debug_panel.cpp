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
    data.sphereRadius = 50.0f;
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
    REQUIRE(lines[3] == "Distanza dal centro 15.0 su 50.0");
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
    REQUIRE(anyLineStartsWith(lines, "Backspace"));
    // Esc no longer quits the game: the game is left from the title menu.
    REQUIRE_FALSE(anyLineStartsWith(lines, "Esc"));
}

TEST_CASE("the panel's numbers come from the scene")
{
    DebugScene scene;
    DebugSceneInput input;
    input.camera.forward = 1.0f;
    scene.update(input, 1.0f); // 10 units towards -Z

    const DebugPanelData data = debugPanelData(scene, 58);

    REQUIRE(data.framesPerSecond == 58);
    REQUIRE(data.cameraPosition.z < -9.9f);
    REQUIRE(data.distanceFromCentre > 9.9f);
    REQUIRE(data.distanceFromCentre < 10.1f);
    REQUIRE(data.sphereRadius == 50.0f);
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

TEST_CASE("the panel lists the keys that show, hide and reset")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());

    REQUIRE(anyLineStartsWith(lines, "1 / 2 / 3"));
    REQUIRE(anyLineStartsWith(lines, "R "));
}

TEST_CASE("with the panel hidden, a hint says how to bring it back")
{
    REQUIRE(std::string(hiddenPanelHint) == "3: pannello");
}

TEST_CASE("the panel lists the key of the distant stars")
{
    const std::vector<std::string> lines = debugPanelLines(sampleData());
    REQUIRE(anyLineStartsWith(lines, "1 / 2 / 3 / 4"));
}
