#pragma once

#include "ship_view_point.h"
#include "vec3.h"

#include <string>

// Finding the way back to the defence sphere from far out in the
// exploration sphere (Federico's decision, NDS-METEOR-58): a small arrow
// round the reticle that points towards the defence sphere's centre, with
// the distance beside it, and the defence sphere's circles drawn bolder the
// farther the ship is.
// Plain C++: no raylib here, so it can be tested without a window.

namespace home_arrow {
// In pixels of a window 720 high (ADR-9).
constexpr int ringRadius = 64; // from the reticle's middle, beyond its icons
constexpr int length = 12;     // from the arrow's base to its tip
constexpr int width = 10;      // across its base
constexpr int textGap = 6;     // from the tip to the distance
constexpr int fontSize = 16;
constexpr float opacity = 0.9f;
} // namespace home_arrow

namespace defence_sphere_look {
// Out of the defence sphere its circles are drawn as several rings side by
// side, up to this many more on each side of the real one at the edge of
// the exploration sphere.
constexpr int mostExtraRings = 2;
// How far apart the rings are, as a share of the distance to the centre:
// about a pixel apart, wherever the ship is.
constexpr float ringSpacingPerDistance = 0.0016f;
} // namespace defence_sphere_look

// A direction on the screen: right and down, of length 1.
struct ScreenDirection {
    float right = 0.0f;
    float down = 1.0f;
};

// Which way on the screen the arrow points from the reticle towards
// `target`, for the view `view`: straight towards it if it is ahead, and
// the way to turn if it is off to a side or behind; down if it is right
// behind.
ScreenDirection homeArrowDirection(const ViewPoint& view, Vec3 target);

// Whether the arrow shows: only out of the defence sphere.
bool showHomeArrow(float distanceFromCentre, float defenceRadius);

// The distance shown beside the arrow, in whole units.
std::string homeDistanceText(float distanceFromCentre);

// How bold the defence sphere's circles are: 0 inside it, rising evenly to
// 1 at the edge of the exploration sphere.
float defenceSphereEmphasis(float distanceFromCentre, float defenceRadius, float explorationRadius);

// How many more rings are drawn on each side of each circle for `emphasis`.
int extraRingsFor(float emphasis);
