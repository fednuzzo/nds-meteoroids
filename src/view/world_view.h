#pragma once

#include "game/defended_world.h"

#include <vector>

// The world a map of defence protects (src/game/defended_world), as raylib
// meshes, one for each slice of the cap that can be seen. Its colours are
// already lit, as neither it nor the sun moves (ADR-12).

// Hands the world to the graphics card: after InitWindow().
void loadWorld(const std::vector<WorldSlice>& cap);
// Lets it go: before another map is loaded, and before CloseWindow().
void unloadWorld();

// Draws the world loaded, if any. Call it inside BeginMode3D(), after the
// sky, so that it hides what lies behind it.
void drawWorld();
