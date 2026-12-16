#include "target_marker.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float degreesToRadians = 3.14159265f / 180.0f;

// The view's right and up, at right angles to its forward.
Vec3 rightOf(const ViewPoint& view)
{
    return normalized(cross(view.forward, view.up));
}

} // namespace

ScreenDirection homeArrowDirection(const ViewPoint& view, Vec3 target)
{
    const Vec3 toTarget = target - view.eye;
    const Vec3 right = rightOf(view);
    const Vec3 up = normalized(cross(right, view.forward));
    const float across = dot(toTarget, right);
    const float above = dot(toTarget, up);
    const float flat = std::sqrt(across * across + above * above);
    if (flat < 1e-4f * std::max(1.0f, length(toTarget))) {
        return {}; // straight ahead or right behind: down
    }
    return {across / flat, -above / flat};
}

TargetMarker targetMarker(const ViewPoint& view, Vec3 target, float verticalFieldOfViewDegrees,
    float aspect)
{
    TargetMarker marker;
    const Vec3 toTarget = target - view.eye;
    marker.distance = length(toTarget);

    const Vec3 forward = normalized(view.forward);
    const Vec3 right = rightOf(view);
    const Vec3 up = normalized(cross(right, forward));
    const float ahead = dot(toTarget, forward);
    if (ahead > 0.0f) {
        // Where it falls on the screen, from -1 to 1 across and up.
        const float halfHeight = std::tan(0.5f * verticalFieldOfViewDegrees * degreesToRadians);
        const float x = dot(toTarget, right) / (ahead * halfHeight * aspect);
        const float y = dot(toTarget, up) / (ahead * halfHeight);
        if (std::abs(x) <= target_marker::inViewMargin && std::abs(y) <= target_marker::inViewMargin) {
            marker.inView = true;
            marker.across = 0.5f + 0.5f * x;
            marker.down = 0.5f - 0.5f * y;
            return marker;
        }
    }
    marker.arrow = homeArrowDirection(view, target);
    return marker;
}

std::string targetDistanceText(float distance)
{
    return std::to_string(static_cast<int>(std::lround(distance)));
}

std::array<MarkerCorner, 4> targetMarkerCorners()
{
    return {{{0.0f, -0.5f}, {0.5f, 0.0f}, {0.0f, 0.5f}, {-0.5f, 0.0f}}};
}
