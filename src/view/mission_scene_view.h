#pragma once

#include "game/mission_scene.h"

// Draws a mission with raylib: the flight, the objectives' panel on the
// left, and the pause menu when it is open, unless `showPauseMenu` is false
// (as when the options are drawn over it). Call it between BeginDrawing()
// and EndDrawing().
void drawMissionScene(const MissionScene& mission, bool showPauseMenu = true);
