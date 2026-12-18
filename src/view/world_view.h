#pragma once

#include "game/defended_world.h"

#include <optional>
#include <vector>

// The world a map of defence protects (src/game/defended_world), as raylib
// meshes, one for each slice of the cap that can be seen. Its colours are
// already lit, as neither it nor the sun moves (ADR-12); they change only
// where a crater is dug.

// Hands the world, if there is one, to the graphics card: after InitWindow().
void loadWorld(std::optional<WorldGround> ground);
// Lets it go: before another map is loaded, and before CloseWindow().
void unloadWorld();

// Draws the world loaded, if any, with the `craters` dug in it so far: a
// new one is dug as it is drawn. Call it inside BeginMode3D(), after the sky, so
// that it hides what lies behind it.
void drawWorld(const std::vector<WorldCrater>& craters);
