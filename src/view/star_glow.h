#pragma once

#include "game/star_tint.h"

#include "raylib.h"

// The soft halo of light round a star, so it looks radiant rather than a
// hard dot. The halo is a small white disc, made by code when the game
// starts (ADR-4), whose light fades smoothly to nothing at its edge.
// Halos add their light to what is behind them, so where two meet they
// simply shine a little more.

// Makes the halo's picture: after InitWindow(), before anything is drawn.
void loadStarGlow();
// Lets the picture go: before CloseWindow().
void unloadStarGlow();

// Halos are drawn between these two calls, after the stars themselves.
// In the 3D scene they do not hide what lies behind them.
void beginStarGlows();
void endStarGlows();

// The colour of a star's light: its tint, as bright as `light` (0 to 1).
Color starColour(const StarTint& tint, float light);

// A halo on the screen, centred on `centre`, reaching `radius` pixels.
// `light` (0 to 1) is how bright it is at its heart; it takes the star's tint.
void drawStarGlow(Vector2 centre, float radius, const StarTint& tint, float light);

// A halo in the 3D scene, always facing the camera, `size` units across.
void drawStarGlow3D(const Camera3D& camera, Vector3 position, float size,
    const StarTint& tint, float light);
