#pragma once

// The debug scene: the test bench where game elements are placed and tried
// one at a time, before they enter the main flow of the game.
// Plain C++: no raylib here, so it can be tested without a window.
// How it looks is drawn in src/view/debug_scene_view.
//
// For now the scene is empty. The camera, the boundary sphere, the info panel
// and the time controls are added here one issue at a time.

class DebugScene {
public:
    static constexpr const char* labelText = "SCENA DI DEBUG";

    // Advances the scene by `seconds`. Nothing moves yet.
    void update(float seconds);
};
