#pragma once

#include "game/meteoroid.h"
#include "game/world_fall.h"

#include "raylib.h"

#include <vector>

// Draws what happens to the meteoroids that got past (src/game/world_fall):
// the fire behind those falling on the world below, and the blasts on its
// ground, all as soft light added to what is behind. Call it inside
// BeginMode3D(camera), after the solid things.
void drawWorldFalls(const std::vector<Meteoroid>& meteoroids,
    const std::vector<WorldImpact>& impacts, const Camera3D& camera);
