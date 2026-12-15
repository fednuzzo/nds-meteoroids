#include "bounds_sphere.h"

#include <cmath>

Vec3 keepInside(const BoundsSphere& sphere, Vec3 position)
{
    const float limit = sphere.radius - BoundsSphere::edgeMargin;
    const Vec3 fromCentre = position - sphere.centre;
    const float distance = length(fromCentre);

    if (distance <= limit) {
        return position;
    }
    return sphere.centre + fromCentre * (limit / distance);
}

std::vector<Vec3> circlePoints(const BoundsSphere& sphere, Axis axis, int segments)
{
    constexpr float fullTurn = 6.2831853f; // 2 pi radians

    std::vector<Vec3> points;
    points.reserve(static_cast<std::size_t>(segments));

    for (int i = 0; i < segments; ++i) {
        const float angle = fullTurn * static_cast<float>(i) / static_cast<float>(segments);
        const float a = sphere.radius * std::cos(angle);
        const float b = sphere.radius * std::sin(angle);

        // The circle lies on the plane at right angles to its axis.
        Vec3 offset{};
        switch (axis) {
        case Axis::X:
            offset = {0.0f, a, b};
            break;
        case Axis::Y:
            offset = {a, 0.0f, b};
            break;
        case Axis::Z:
            offset = {a, b, 0.0f};
            break;
        }
        points.push_back(sphere.centre + offset);
    }
    return points;
}
