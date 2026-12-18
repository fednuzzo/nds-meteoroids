#pragma once

#include "game/meteoroid.h"
#include "game/meteoroid_damage.h"
#include "game/sun_light.h"

#include "raylib.h"

#include <vector>

// The meteoroids as raylib meshes, each with its own rock. A meteoroid's
// mesh is made the first time it is drawn and let go once it is no longer
// in the scene, so meteoroids can come and go (and, later, break apart).
// They turn, so their light is worked out again every frame (ADR-12).

// Draws the meteoroids, lit by `light`. Call it inside BeginMode3D().
void drawMeteoroids(const std::vector<Meteoroid>& meteoroids, const SceneLight& light);

// Draws the flashes where lasers have just hit the hard ones without breaking
// them, and the bursts of those just broken, light added to what is behind. Call it inside BeginMode3D(camera),
// after the solid things.
void drawMeteoroidStrikes(const std::vector<Meteoroid>& meteoroids,
    const std::vector<MeteoroidBurst>& bursts, const Camera3D& camera);

// Lets every mesh go: before CloseWindow().
void unloadMeteoroids();
