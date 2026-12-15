#pragma once

#include "game/ship_model.h"
#include "game/sun_light.h"

// The ship as a raylib mesh. Its glints change with the point it is seen
// from, so its colours are lit again on every frame (ADR-12) and only they
// are sent to the graphics card; raylib's own shader draws them as they are.

// Hands the ship to the graphics card: after InitWindow().
void loadShip(const ShipModel& model);
// Lets it go: before CloseWindow().
void unloadShip();

// Draws the ship in `pose`, lit by `light` as seen from `eye`. Call it
// inside BeginMode3D().
void drawShip(const ShipModel& model, const ShipPose& pose, const SceneLight& light, Vec3 eye);
