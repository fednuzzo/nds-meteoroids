#pragma once

#include "game/planet.h"
#include "game/sun_light.h"

#include <vector>

// The planets as raylib meshes: both spheres of each planet, with the
// sun's light already in the colour of every point (ADR-12). raylib's own
// shader draws the colours as they are, so no shader of ours is needed.

// Hands the planets to the graphics card: after InitWindow().
void loadPlanets(const std::vector<Planet>& planets, const SceneLight& light);
// Lets them go: before CloseWindow().
void unloadPlanets();

// Draws the planets loaded, each at its centre. Call it inside
// BeginMode3D().
void drawPlanets(const std::vector<Planet>& planets);
