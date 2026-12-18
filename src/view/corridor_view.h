#pragma once

#include "game/defence_corridor.h"
#include "game/vec3.h"

// Draws the corridor of defence (src/game/defence_corridor) as thin
// see-through light blue lines, `strength` of their full light, seen from
// `eye`. Call it inside BeginMode3D(), after the solid things.
void drawCorridor(const DefenceCorridor& corridor, float strength, float sceneSeconds, Vec3 eye);
