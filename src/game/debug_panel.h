#pragma once

#include "debug_scene.h"
#include "vec3.h"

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
    float sphereRadius = 0.0f;
    bool mouseCaptured = true;
    bool timePaused = false;
    bool timeSlowMotion = false;
    float sceneSeconds = 0.0f; // scene time passed so far
};

// What stays on screen while the panel is hidden, so the way to bring it back
// is not lost.
inline constexpr const char* hiddenPanelHint = "3: pannello";

// Gathers the panel's numbers from the scene and the frame rate.
DebugPanelData debugPanelData(const DebugScene& scene, int framesPerSecond);

// The lines of the panel, top to bottom: the numbers, an empty line, then the
// keys of the scene.
std::vector<std::string> debugPanelLines(const DebugPanelData& data);
