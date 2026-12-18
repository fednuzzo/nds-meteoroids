#pragma once

#include "debug_scene.h"
#include "vec3.h"

#include <optional>
#include <string>
#include <vector>

// The info panel of the debug scene: what it shows, already written as lines
// of text. Plain C++: no raylib here, so it can be tested without a window.
// The drawing in src/view/debug_scene_view only writes these lines.

// The numbers the panel shows.
struct DebugPanelData {
    int framesPerSecond = 0;
    Vec3 cameraPosition{};
    float yawDegrees = 0.0f;   // 0 looks towards -Z; positive is to the right
    float pitchDegrees = 0.0f; // 0 looks level; positive is up
    float distanceFromCentre = 0.0f;
    float explorationRadius = 0.0f; // how far from the centre the ship can go
    bool insideDefence = true;      // in the sphere, or corridor, they cross
    bool mouseCaptured = true;
    bool timePaused = false;
    bool timeSlowMotion = false;
    float sceneSeconds = 0.0f; // scene time passed so far
    int meteoroidsInFlight = 0;
    int meteoroidsPassed = 0;  // got past: out the other side of the sphere
    int meteoroidsDestroyed = 0; // hit by the lasers
    std::optional<int> impacts;  // fallen on the world below, if there is one
    float shieldCharge = 1.0f;   // 0 just spent, 1 full
    int shipDestroyed = 0;       // how many times meteoroids destroyed the ship
    bool shipAlive = true;
};

// Gathers the panel's numbers from the scene and the frame rate.
DebugPanelData debugPanelData(const DebugScene& scene, int framesPerSecond);

// The lines of the panel, top to bottom: the numbers, an empty line, then the
// keys of the scene.
std::vector<std::string> debugPanelLines(const DebugPanelData& data);
