#pragma once

#include "game/sun_light.h"

#include "raylib.h"

// Draws the sun of `light`: a warm, bright ball of `radius` with two soft
// halos round it, a small strong one and a wide faint one (the stars' halo,
// src/view/star_glow). The sun takes no light: it is the light (ADR-12).
// Call it inside BeginMode3D(camera).
void drawSun(const SceneLight& light, float radius, const Camera3D& camera);
