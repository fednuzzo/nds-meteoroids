#pragma once

#include "free_camera.h"
#include "ship_model.h"
#include "vec3.h"

// The view from the ship: not quite first person, but a very close third
// person, as if peeping over the top of the ship. The tip and the guns are
// in sight, ahead and below.
// Plain C++: no raylib here, so it can be tested without a window.

// Where the eye is, which way it looks, and which way is up for it.
struct ViewPoint {
    Vec3 eye;
    Vec3 forward{0.0f, 0.0f, -1.0f};
    Vec3 up{0.0f, 1.0f, 0.0f};
};

namespace ship_view {

// How tall the view is, from its bottom edge to its top edge.
constexpr float verticalFieldOfViewDegrees = 60.0f;
// Where the eye sits in the ship's own frame: just above the top corner
// (at y = halfHeight) and a little behind the back (at z = 0).
constexpr float eyeHeight = 0.85f;
constexpr float eyeBehind = 0.6f;

} // namespace ship_view

// The ship flown by the player: where the player is, pointing where the
// player looks, level from side to side.
ShipPose shipPoseOf(const FreeCamera& player);

// The eye just above and behind the top of the ship in `pose`, looking the
// way the ship points.
ViewPoint viewPointOf(const ShipPose& pose);
