#pragma once

#include "game/planet_system.h"
#include "game/sun_light.h"

#include "raylib.h"

// The Earth (src/game/earth_surface): a smooth ball with two pictures on it,
// the day's and the cities' lights, and the thin blue edge of its air. The
// sun's light is worked out on the ball's points (ADR-12) and multiplies the
// pictures, which raylib's own shader does already. The pictures are made by
// code (ADR-4).

// Makes the pictures of the Earth of `plan`: after InitWindow(). A system can
// have two Earths, each with its own.
void loadEarth(const PlanetPlan& plan);
// Lets the pictures of every Earth go, on leaving a map.
void unloadEarthPictures();
// Lets go of everything else too: before CloseWindow().
void unloadEarth();

// Draws the Earth of `plan` in `pose`. Call it inside BeginMode3D(camera).
void drawEarth(const PlanetPlan& plan, const PlanetPose& pose, const SceneLight& light);
// Draws the edge of its air, light added to what is behind: after every
// planet, so that it lies over them.
void drawEarthAir(const PlanetPlan& plan, const PlanetPose& pose, const SceneLight& light,
    const Camera3D& camera);
