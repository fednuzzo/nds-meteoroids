#include "bounds_sphere.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

constexpr float fullTurn = 6.2831853f; // 2 pi radians
constexpr float halfTurn = 3.14159265f;

} // namespace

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

float edgeWarning(const BoundsSphere& sphere, Vec3 position, float warningDistance)
{
    const float toEdge = sphere.radius - length(position - sphere.centre);
    if (toEdge >= warningDistance) {
        return 0.0f;
    }
    const float closeness = std::clamp(1.0f - toEdge / warningDistance, 0.0f, 1.0f);
    // Smooth at both ends: it starts gently and settles on the edge.
    return closeness * closeness * (3.0f - 2.0f * closeness);
}

std::vector<std::vector<Vec3>> gridLines(const BoundsSphere& sphere, int meridians,
    int parallels, int segmentsPerLine)
{
    // A point of the sphere from its height angle (0 at the top pole, pi at
    // the bottom one) and its angle round the Y axis.
    auto pointAt = [&sphere](float fromTop, float round) {
        const float across = std::sin(fromTop);
        return sphere.centre + Vec3{
            sphere.radius * across * std::cos(round),
            sphere.radius * std::cos(fromTop),
            sphere.radius * across * std::sin(round)};
    };

    std::vector<std::vector<Vec3>> lines;
    lines.reserve(static_cast<std::size_t>(meridians + parallels));

    for (int m = 0; m < meridians; ++m) {
        const float round = fullTurn * static_cast<float>(m) / static_cast<float>(meridians);
        std::vector<Vec3> line;
        line.reserve(static_cast<std::size_t>(segmentsPerLine / 2 + 1));
        const int steps = segmentsPerLine / 2; // half a turn, pole to pole
        for (int i = 0; i <= steps; ++i) {
            line.push_back(pointAt(halfTurn * static_cast<float>(i) / static_cast<float>(steps), round));
        }
        lines.push_back(std::move(line));
    }

    for (int p = 1; p <= parallels; ++p) {
        const float fromTop = halfTurn * static_cast<float>(p) / static_cast<float>(parallels + 1);
        std::vector<Vec3> line;
        line.reserve(static_cast<std::size_t>(segmentsPerLine));
        for (int i = 0; i < segmentsPerLine; ++i) {
            line.push_back(pointAt(fromTop, fullTurn * static_cast<float>(i) / static_cast<float>(segmentsPerLine)));
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

float gridOpacityAt(Vec3 point, Vec3 ship, float warning)
{
    using namespace exploration_edge;
    const float distance = length(point - ship);
    const float nearness = std::clamp(
        1.0f - (distance - clearReach) / (fadedReach - clearReach), 0.0f, 1.0f);
    return warning * nearness;
}

float defenceSphereEmphasis(float distanceFromCentre, float defenceRadius, float explorationRadius)
{
    if (distanceFromCentre <= defenceRadius || explorationRadius <= defenceRadius) {
        return 0.0f;
    }
    return std::clamp(
        (distanceFromCentre - defenceRadius) / (explorationRadius - defenceRadius), 0.0f, 1.0f);
}

int extraRingsFor(float emphasis)
{
    return static_cast<int>(std::lround(
        std::clamp(emphasis, 0.0f, 1.0f) * static_cast<float>(defence_sphere_look::mostExtraRings)));
}
