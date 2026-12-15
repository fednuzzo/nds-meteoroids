#pragma once

#include "vec3.h"

#include <vector>

// The sphere that bounds the debug scene: the player can move anywhere inside
// it and up to its edge, but never out of it.
// Plain C++: no raylib here, so it can be tested without a window.
struct BoundsSphere {
    // How far inside the edge the player stops, so the circles drawn on the
    // edge are never cut by the camera.
    static constexpr float edgeMargin = 0.5f;

    Vec3 centre{};
    float radius = 50.0f;
};

enum class Axis { X, Y, Z };

// The same position if it is inside the sphere; otherwise the nearest point
// on its limit (radius minus the edge margin), in the same direction from the
// centre. Applied after every movement, it lets the player slide along the
// edge instead of stopping dead.
Vec3 keepInside(const BoundsSphere& sphere, Vec3 position);

// `segments` points evenly spaced on the great circle of the sphere that goes
// round `axis`. Joined one after the other, and the last back to the first,
// they draw the circle.
std::vector<Vec3> circlePoints(const BoundsSphere& sphere, Axis axis, int segments);
