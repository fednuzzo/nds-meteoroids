#pragma once

#include "game/sun_light.h"

#include "raylib.h"

// The sun: a blinding heart without an edge, flames streaming out of it
// (src/game/sun_fire) and a wide warm halo (the stars', src/view/star_glow).
// It takes no light: it is the light (ADR-12). Its pictures are made by code
// when the game starts (ADR-4).

// Makes the sun's pictures: after InitWindow().
void loadSun();
// Lets them go: before CloseWindow().
void unloadSun();

// Draws the sun of `light`, some `radius` large, after `seconds` of the
// scene's time, which moves its flames. Call it inside BeginMode3D(camera).
void drawSun(const SceneLight& light, float radius, float seconds, const Camera3D& camera);

// The glare of the sun over the whole picture, `strength` (0 to 1) strong
// (src/game/sun_glare): a veil of light and rays from where the sun is. Call
// it after EndMode3D(), before what must stay easy to read.
void drawSunGlare(const SceneLight& light, float strength, const Camera3D& camera);
