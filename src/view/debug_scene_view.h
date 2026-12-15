#pragma once

#include "game/debug_scene.h"

// Draws the debug scene with raylib, and its pause menu when it is open,
// unless `showPauseMenu` is false (as when the options are drawn over it).
// Call it between BeginDrawing() and EndDrawing().
void drawDebugScene(const DebugScene& debugScene, bool showPauseMenu = true);
