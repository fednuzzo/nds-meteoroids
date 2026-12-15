#pragma once

#include "raylib.h"

// A puff of cloud: a soft, ragged patch of white, made by code when the
// game starts (ADR-4). Unlike the stars' halo it has no bright heart and
// does not add light: it covers what is behind it, partly, like a veil.

// Makes the puff's picture: after InitWindow(), before anything is drawn.
void loadCloudPuff();
// Lets the picture go: before CloseWindow().
void unloadCloudPuff();

// Puffs are drawn between these two calls. In the 3D scene they do not
// hide one another, but what stands in front of them hides them.
void beginCloudPuffs();
void endCloudPuffs();

// A puff in the 3D scene, always facing the camera, `size` units across,
// turned by `turnDegrees` on the screen, of `colour` (its alpha is how
// much it covers).
void drawCloudPuff3D(const Camera3D& camera, Vector3 position, float size, float turnDegrees,
    Color colour);
