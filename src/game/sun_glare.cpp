#include "sun_glare.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace {

constexpr float pi = 3.14159265f;

// Whether the line from `eye` along `way` (of length 1) meets the sphere
// before going `distance` far.
bool meetsSphere(Vec3 eye, Vec3 way, float distance, const SunBlocker& sphere)
{
    const Vec3 to = sphere.centre - eye;
    const float along = dot(to, way);
    if (along <= 0.0f || along - sphere.radius > distance) {
        return false;
    }
    return length(to - way * along) < sphere.radius;
}

// Whether the same line, in the ship's own frame, meets a triangle (the
// method of Möller and Trumbore).
bool meetsTriangle(Vec3 eye, Vec3 way, Vec3 a, Vec3 b, Vec3 c)
{
    const Vec3 ab = b - a;
    const Vec3 ac = c - a;
    const Vec3 p = cross(way, ac);
    const float facing = dot(ab, p);
    if (std::abs(facing) < 1e-8f) {
        return false;
    }
    const Vec3 from = eye - a;
    const float u = dot(from, p) / facing;
    const Vec3 q = cross(from, ab);
    const float v = dot(way, q) / facing;
    return u >= 0.0f && v >= 0.0f && u + v <= 1.0f && dot(ac, q) / facing > 0.0f;
}

bool meetsShip(Vec3 eye, Vec3 way, const ShipModel& ship, const ShipPose& pose)
{
    auto toOwn = [&pose](Vec3 v) {
        return Vec3{dot(v, pose.right()), dot(v, pose.up), -dot(v, pose.forward)};
    };
    const Vec3 ownEye = toOwn(eye - pose.position);
    const Vec3 ownWay = toOwn(way);
    return std::any_of(ship.triangles.begin(), ship.triangles.end(), [&](const auto& t) {
        return meetsTriangle(ownEye, ownWay, ship.points[t[0]], ship.points[t[1]], ship.points[t[2]]);
    });
}

} // namespace

float glareAt(float angle)
{
    using namespace sun_glare;
    const float degrees = angle * 180.0f / pi;
    const float near = std::clamp(
        (noneBeyondDegrees - degrees) / (noneBeyondDegrees - fullWithinDegrees), 0.0f, 1.0f);
    return near * near * near;
}

float sunShown(Vec3 eye, Vec3 sun, float sunRadius, const std::vector<SunBlocker>& blockers,
    const ShipModel* ship, const ShipPose& pose)
{
    // A few points spread over the disc, as it faces the eye: its middle and
    // two rings round it.
    const Vec3 sight = normalized(sun - eye);
    const Vec3 side = normalized(cross(sight,
        std::abs(sight.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f}));
    const Vec3 up = cross(side, sight);
    std::vector<Vec3> points{sun};
    constexpr std::array<std::array<float, 2>, 2> ringsOf{{{0.5f, 6.0f}, {0.87f, 12.0f}}};
    for (const auto& [share, count] : ringsOf) {
        for (float i = 0.0f; i < count; i += 1.0f) {
            const float turn = 2.0f * pi * i / count;
            points.push_back(sun
                + (side * std::cos(turn) + up * std::sin(turn)) * (share * sunRadius));
        }
    }

    const auto seen = std::count_if(points.begin(), points.end(), [&](Vec3 point) {
        const float distance = length(point - eye);
        const Vec3 way = (point - eye) * (1.0f / distance);
        return std::none_of(blockers.begin(), blockers.end(),
                   [&](const SunBlocker& b) { return meetsSphere(eye, way, distance, b); })
            && (ship == nullptr || !meetsShip(eye, way, *ship, pose));
    });
    return static_cast<float>(seen) / static_cast<float>(points.size());
}

void SunGlare::update(float wanted, float seconds)
{
    const float follow = wanted > strength_ ? sun_glare::dazzleSeconds : sun_glare::recoverSeconds;
    strength_ += (wanted - strength_) * (1.0f - std::exp(-seconds / follow));
}

float SunGlare::strength() const
{
    return strength_;
}

void SunGlare::reset()
{
    strength_ = 0.0f;
}
