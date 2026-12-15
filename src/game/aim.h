#pragma once

#include "ship_model.h"
#include "vec3.h"

// Where the ship's guns are aiming: the point the reticle marks on the
// screen. Plain C++: no raylib here, so it can be tested without a window.

// How far ahead of the guns the aimed point is, in the scene's units.
constexpr float aimDistance = 60.0f;

// The point straight ahead of the ship in `pose`, `aimDistance` beyond the
// middle of its two guns' muzzles. As the ship leans, it moves a little.
Vec3 aimPoint(const ShipModel& model, const ShipPose& pose);
