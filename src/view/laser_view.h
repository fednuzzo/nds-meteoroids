#pragma once

#include "game/lasers.h"
#include "game/ship_model.h"

#include "raylib.h"

// Draws the lasers as red, bright beams (src/game/laser_look), and the
// flash at the ship's muzzles just after a shot. Drawn after the ship and
// the solid things of the scene: the lasers' light adds to what is behind.
void drawLasers(const Lasers& lasers, const ShipModel& ship, const ShipPose& pose,
    const Camera3D& camera);
