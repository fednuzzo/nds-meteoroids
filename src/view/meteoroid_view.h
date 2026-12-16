#pragma once

#include "game/meteoroid.h"
#include "game/sun_light.h"

#include <vector>

// The meteoroids as raylib meshes, each with its own rock. A meteoroid's
// mesh is made the first time it is drawn and let go once it is no longer
// in the scene, so meteoroids can come and go (and, later, break apart).
// They turn, so their light is worked out again every frame (ADR-12).

// Draws the meteoroids, lit by `light`. Call it inside BeginMode3D().
void drawMeteoroids(const std::vector<Meteoroid>& meteoroids, const SceneLight& light);

// Lets every mesh go: before CloseWindow().
void unloadMeteoroids();
