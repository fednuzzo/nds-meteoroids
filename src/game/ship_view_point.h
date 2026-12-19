#pragma once

#include "free_camera.h"
#include "ship_model.h"
#include "vec3.h"

// The view of the ship: third person, from behind and a little above it
// (Federico's decision, NDS-METEOR-119), so that the whole ship is in sight
// ahead and below, its engines' fire included.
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
// Where the eye sits in the ship's own frame: over its middle and behind it.
constexpr float eyeHeight = 1.5f;
constexpr float eyeBehind = 4.3f;

} // namespace ship_view

// The ship flown by the player: where the player is, pointing where the
// player looks, level from side to side.
ShipPose shipPoseOf(const FreeCamera& player);

// The eye behind and above the ship in `pose`, looking the
// way the ship points.
ViewPoint viewPointOf(const ShipPose& pose);
