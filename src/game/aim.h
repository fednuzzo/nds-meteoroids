#pragma once

#include "ship_model.h"
#include "vec3.h"

#include <vector>

// Where the ship's guns are aiming: the point the reticle marks on the
// screen. Plain C++: no raylib here, so it can be tested without a window.

// How far ahead of the guns the aimed point is, in the scene's units.
constexpr float aimDistance = 100.0f;

// The point straight ahead of the ship in `pose`, `aimDistance` beyond the
// middle of its two guns' muzzles. As the ship leans, it moves a little.
Vec3 aimPoint(const ShipModel& model, const ShipPose& pose);

// Something that can be shot at: a ball round `centre`.
struct AimTarget {
    Vec3 centre;
    float radius = 1.0f;
};

// Where the guns must fire for the lasers to pass where the reticle is seen
// to be. The eye is above and behind the guns, so what the reticle covers
// depends on how far one looks: this is the point of the eye's line through
// `aim` as far as the nearest target on it, or `aim` itself if there is none.
// Targets nearer than `nearest` to the eye, such as beside the ship, do not
// count.
Vec3 firingPoint(Vec3 eye, Vec3 aim, const std::vector<AimTarget>& targets, float nearest);
