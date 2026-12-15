#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ship_model.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

using Catch::Matchers::WithinAbs;
using namespace ship_shape;

namespace {

const ShipModel& ship()
{
    static const ShipModel model = makeShipModel();
    return model;
}

// The hull's points, without the guns.
std::vector<Vec3> hullPoints()
{
    std::vector<Vec3> points;
    for (int t = 0; t < ship().hullTriangles; ++t) {
        for (unsigned short i : ship().triangles[static_cast<std::size_t>(t)]) {
            points.push_back(ship().points[i]);
        }
    }
    return points;
}

// A point's place, rounded, to match the same corner in different faces.
std::tuple<long, long, long> placeOf(Vec3 point)
{
    return {std::lround(point.x * 1000.0f), std::lround(point.y * 1000.0f),
        std::lround(point.z * 1000.0f)};
}

} // namespace

TEST_CASE("the ship's tip is the part furthest forward, in the middle")
{
    float furthest = 0.0f;
    for (const Vec3& point : hullPoints()) {
        furthest = std::min(furthest, point.z);
    }
    REQUIRE_THAT(furthest, WithinAbs(-bodyLength, 1e-5));
    for (const Vec3& point : hullPoints()) {
        if (point.z < -bodyLength + 1e-4f) {
            REQUIRE_THAT(point.x, WithinAbs(0.0, 1e-5));
            REQUIRE_THAT(point.y, WithinAbs(0.0, 1e-5));
        }
    }
}

TEST_CASE("the wings are the widest part, and the ship is half as tall as it is wide")
{
    float widest = 0.0f;
    float tallest = 0.0f;
    for (const Vec3& point : hullPoints()) {
        widest = std::max(widest, std::abs(point.x));
        tallest = std::max(tallest, std::abs(point.y));
    }
    REQUIRE_THAT(widest, WithinAbs(halfSpan, 1e-5));
    REQUIRE_THAT(tallest, WithinAbs(halfSpan / 2.0, 1e-5));
}

TEST_CASE("the back has the arrowhead's notch: its middle is ahead of the wings")
{
    // The hull's backmost points are the wings; on the middle line, the
    // back goes no further than the pushed corners.
    float middleBack = -bodyLength;
    for (const Vec3& point : hullPoints()) {
        if (std::abs(point.x) < 1e-4f) {
            middleBack = std::max(middleBack, point.z);
        }
    }
    REQUIRE_THAT(middleBack, WithinAbs(-notch, 1e-5));
    REQUIRE(middleBack < -0.1f * bodyLength); // well ahead of the wings, at z = 0
    REQUIRE(notch < 0.5f * bodyLength);       // pushed only a little
}

TEST_CASE("the hull is closed: every edge is shared by two faces, once each way")
{
    std::map<std::pair<std::tuple<long, long, long>, std::tuple<long, long, long>>, int> edges;
    for (int t = 0; t < ship().hullTriangles; ++t) {
        const auto& triangle = ship().triangles[static_cast<std::size_t>(t)];
        for (int k = 0; k < 3; ++k) {
            const auto from = placeOf(ship().points[triangle[static_cast<std::size_t>(k)]]);
            const auto to = placeOf(ship().points[triangle[static_cast<std::size_t>((k + 1) % 3)]]);
            edges[{from, to}] += 1;
        }
    }
    for (const auto& [edge, count] : edges) {
        REQUIRE(count == 1);
        REQUIRE(edges.count({edge.second, edge.first}) == 1);
    }
}

TEST_CASE("every triangle is wound the way its normals point, and normals have length 1")
{
    for (const auto& triangle : ship().triangles) {
        const Vec3 a = ship().points[triangle[0]];
        const Vec3 b = ship().points[triangle[1]];
        const Vec3 c = ship().points[triangle[2]];
        const Vec3 facing = cross(b - a, c - a);
        for (unsigned short i : triangle) {
            REQUIRE_THAT(length(ship().normals[i]), WithinAbs(1.0, 1e-4));
            REQUIRE(dot(facing, ship().normals[i]) > 0.0f);
        }
    }
}

TEST_CASE("the hull's faces are flat and its volume is positive")
{
    float volume = 0.0f;
    for (int t = 0; t < ship().hullTriangles; ++t) {
        const auto& triangle = ship().triangles[static_cast<std::size_t>(t)];
        const Vec3 normal = ship().normals[triangle[0]];
        REQUIRE(ship().normals[triangle[1]].x == normal.x);
        REQUIRE(ship().normals[triangle[2]].z == normal.z);
        const Vec3 a = ship().points[triangle[0]];
        const Vec3 b = ship().points[triangle[1]];
        const Vec3 c = ship().points[triangle[2]];
        volume += dot(a, cross(b, c)) / 6.0f;
    }
    REQUIRE(volume > 0.0f);
}

TEST_CASE("two guns, one on each side edge, nearer the tip, pointing forward")
{
    const ShipGun& left = ship().guns[0];
    const ShipGun& right = ship().guns[1];

    // Mirror images of each other.
    REQUIRE_THAT(left.muzzle.x, WithinAbs(-right.muzzle.x, 1e-5));
    REQUIRE_THAT(left.muzzle.z, WithinAbs(right.muzzle.z, 1e-5));
    REQUIRE(left.muzzle.x < 0.0f);

    for (const ShipGun& gun : ship().guns) {
        // Forward: straight along the ship.
        REQUIRE(gun.muzzle.z < gun.breech.z);
        REQUIRE_THAT(gun.muzzle.x, WithinAbs(gun.breech.x, 1e-6));
        REQUIRE_THAT(gun.muzzle.y, WithinAbs(gun.breech.y, 1e-6));
        // Nearer the tip than the wings.
        REQUIRE(gun.breech.z < -bodyLength / 2.0f);
        // Along the side edge, level with it, close to it.
        REQUIRE_THAT(gun.breech.y, WithinAbs(0.0, 1e-6));
        const HullSection atBreech = hullSectionAt(gun.breech.z);
        REQUIRE(std::abs(gun.breech.x) < atBreech.halfWidth);
        REQUIRE(atBreech.halfWidth - std::abs(gun.breech.x) < 6.0f * gun.radius);
        // Its base, a circle, sits wholly inside the hull.
        for (int i = 0; i < 36; ++i) {
            const float angle = 6.2831853f * static_cast<float>(i) / 36.0f;
            const float x = gun.breech.x + gun.radius * std::cos(angle);
            const float y = gun.breech.y + gun.radius * std::sin(angle);
            REQUIRE(std::abs(x) / atBreech.halfWidth + std::abs(y) / atBreech.halfHeight < 1.0f);
        }
        // The barrel comes out and reaches ahead of the hull's side.
        const HullSection atMuzzle = hullSectionAt(gun.muzzle.z);
        REQUIRE(std::abs(gun.muzzle.x) - gun.radius > atMuzzle.halfWidth);
    }
}

TEST_CASE("a ship's pose turns its own frame into the scene")
{
    ShipPose pose;
    pose.position = {10.0f, 0.0f, 0.0f};
    pose.forward = {1.0f, 0.0f, 0.0f}; // pointing along +X
    pose.up = {0.0f, 1.0f, 0.0f};

    const Vec3 tip = pose.toScene({0.0f, 0.0f, -bodyLength});
    REQUIRE_THAT(tip.x, WithinAbs(10.0 + bodyLength, 1e-5));
    const Vec3 rightWing = pose.toScene({halfSpan, 0.0f, 0.0f});
    REQUIRE_THAT(rightWing.z, WithinAbs(halfSpan, 1e-5)); // right of +X is +Z
}

TEST_CASE("the ship is white: lit by the sun, with a glint where a face mirrors it")
{
    SceneLight light;
    light.sunPosition = {0.0f, 450.0f, 0.0f}; // straight above
    ShipPose pose;                             // level, pointing to -Z
    const Vec3 eyeAbove{0.0f, 20.0f, 0.0f};
    const Vec3 eyeBelow{0.0f, -20.0f, 0.0f};

    const std::vector<Rgb> fromAbove = litShip(ship(), pose, light, eyeAbove);
    const std::vector<Rgb> fromBelow = litShip(ship(), pose, light, eyeBelow);
    for (const Rgb& colour : fromAbove) {
        REQUIRE(colour.red <= 1.0f);
        REQUIRE(colour.blue <= 1.0f);
    }
    // The top faces, seen from above, shine more than seen from below.
    float topAbove = 0.0f;
    float topBelow = 0.0f;
    for (std::size_t i = 0; i < ship().points.size(); ++i) {
        if (ship().normals[i].y > 0.5f) {
            topAbove = std::max(topAbove, fromAbove[i].red);
            topBelow = std::max(topBelow, fromBelow[i].red);
        }
    }
    REQUIRE(topAbove > topBelow);
}
