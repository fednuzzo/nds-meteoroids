#pragma once

#include "bounds_sphere.h"
#include "free_camera.h"

// What the player does in the debug scene in one frame.
struct DebugSceneInput {
    CameraInput camera;
    bool toggleMouse = false; // Tab: capture or release the mouse
};

// The debug scene: the test bench where game elements are placed and tried
// one at a time, before they enter the main flow of the game.
// Plain C++: no raylib here, so it can be tested without a window.
// How it looks is drawn in src/view/debug_scene_view.
//
// The player is a free camera that cannot leave the boundary sphere. The info
// panel and the time controls are added here one issue at a time.
class DebugScene {
public:
    static constexpr const char* labelText = "SCENA DI DEBUG";

    // Advances the scene by `seconds` with this frame's input.
    void update(const DebugSceneInput& input, float seconds);

    const FreeCamera& camera() const;
    const BoundsSphere& bounds() const;

    // While the mouse is captured it turns the camera; once released it is
    // free to leave the window, and the camera does not turn.
    bool isMouseCaptured() const;

private:
    FreeCamera camera_;
    BoundsSphere bounds_; // centred on the centre of the scene
    bool mouseCaptured_ = true;
};
