#pragma once

#include "ship_view_point.h"
#include "vec3.h"

#include <array>
#include <string>

// Pointing the player at a target (Federico's decision, NDS-METEOR-63): any
// point of the scene the game wants the player to find. Today the target is
// the centre of the defence sphere, while the ship is out of it; later it
// can be anything else. Two ways of showing it:
// - in view (inside what the camera takes in, whether or not anything is
//   drawn there): a marker right on the target's place on the screen;
// - out of view: an arrow circling the reticle, pointing the way to turn.
// Either way, the distance to the target is written beside it.
// Plain C++: no raylib here, so it can be tested without a window.

namespace target_marker {
// In pixels of a window 720 high (ADR-9).
constexpr int markerSize = 14;  // across the diamond on the target
constexpr int ringRadius = 64;  // of the arrow round the reticle, beyond its icons
constexpr int arrowLength = 12; // from the arrow's base to its tip
constexpr int arrowWidth = 10;  // across its base
constexpr int textGap = 6;      // from the marker or the arrow's tip to the distance
constexpr int fontSize = 16;
constexpr float opacity = 0.9f;
// How far in from the edges of the view the target must be to count as in
// view, as a share of the half-width and half-height: so the marker and its
// distance are never cut by the edge.
constexpr float inViewMargin = 0.9f;
} // namespace target_marker

// A direction on the screen: right and down, of length 1.
struct ScreenDirection {
    float right = 0.0f;
    float down = 1.0f;
};

// How to show a target this frame.
struct TargetMarker {
    bool inView = false;
    // In view: where the target is on the screen, from the left edge and
    // from the top, each from 0 to 1.
    float across = 0.5f;
    float down = 0.5f;
    // Out of view: which way the arrow round the reticle points.
    ScreenDirection arrow;
    // How far the target is from the eye.
    float distance = 0.0f;
};

// Which way on the screen the arrow points from the reticle towards
// `target`, for the view `view`: straight towards it if it is ahead, and
// the way to turn if it is off to a side or behind; down if it is right
// behind.
ScreenDirection homeArrowDirection(const ViewPoint& view, Vec3 target);

// How to show `target` for the view `view`, with a vertical field of view
// of `verticalFieldOfViewDegrees` and a screen `aspect` times wider than
// tall: a marker on it if it is in view, an arrow otherwise.
TargetMarker targetMarker(const ViewPoint& view, Vec3 target, float verticalFieldOfViewDegrees,
    float aspect);

// The distance written beside the marker or the arrow, in whole units.
std::string targetDistanceText(float distance);

// The diamond on the target: its four corners, as offsets from the
// target's place on the screen, as shares of the marker's size (top,
// right, bottom, left).
struct MarkerCorner {
    float right;
    float down;
};
std::array<MarkerCorner, 4> targetMarkerCorners();
