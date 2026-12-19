#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/nds88.h"
#include "game/ship_model.h"

#include <algorithm>
#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

const ShipModel& ship()
{
    static const ShipModel model = makeShipModel();
    return model;
}

} // namespace

TEST_CASE("the player's ship is the NDS88, whole")
{
    const KitMesh mesh = makeNds88();
    REQUIRE(ship().points.size() == mesh.points.size());
    REQUIRE(ship().triangles.size() == mesh.triangles.size());
    REQUIRE(ship().glows.size() == ship().points.size());
    for (std::size_t t = 0; t < mesh.triangles.size(); ++t) {
        REQUIRE(static_cast<int>(ship().triangles[t][2]) == mesh.triangles[t][2]);
    }
}

TEST_CASE("the ship's two guns, left and right, point forward, their mouths on the model")
{
    const ShipGun& left = ship().guns[0];
    const ShipGun& right = ship().guns[1];
    REQUIRE(left.muzzle.x < 0.0f);
    REQUIRE(left.muzzle.x == -right.muzzle.x);
    REQUIRE(left.muzzle.z == right.muzzle.z);
    for (const ShipGun& gun : ship().guns) {
        REQUIRE(gun.muzzle.z < gun.breech.z);
        REQUIRE(gun.muzzle.x == gun.breech.x);
        REQUIRE(gun.muzzle.y == gun.breech.y);
        // The rim of the barrel is right round it, and nothing of the gun
        // reaches further ahead.
        float nearest = 1.0f;
        float foremost = 0.0f;
        for (const Vec3& p : ship().points) {
            nearest = std::min(nearest, length(p - gun.muzzle));
            if (std::abs(p.x - gun.muzzle.x) < 0.04f && std::abs(p.y - gun.muzzle.y) < 0.04f) {
                foremost = std::min(foremost, p.z);
            }
        }
        REQUIRE(nearest < 0.04f);
        REQUIRE_THAT(foremost, WithinAbs(gun.muzzle.z, 1e-4));
    }
}

TEST_CASE("the ship's outline is simple, and fills about the same room as the ship")
{
    REQUIRE(ship().outline.size() < 300);
    Vec3 low{};
    Vec3 high{};
    Vec3 outlineLow{};
    Vec3 outlineHigh{};
    auto widen = [](Vec3& from, Vec3& to, Vec3 p) {
        from = {std::min(from.x, p.x), std::min(from.y, p.y), std::min(from.z, p.z)};
        to = {std::max(to.x, p.x), std::max(to.y, p.y), std::max(to.z, p.z)};
    };
    for (const Vec3& p : ship().points) {
        widen(low, high, p);
    }
    for (const auto& triangle : ship().outline) {
        for (const Vec3& p : triangle) {
            widen(outlineLow, outlineHigh, p);
        }
    }
    REQUIRE_THAT(outlineLow.x, WithinAbs(low.x, 0.05));
    REQUIRE_THAT(outlineHigh.x, WithinAbs(high.x, 0.05));
    REQUIRE_THAT(outlineLow.z, WithinAbs(low.z, 0.2)); // the probe is left out
    REQUIRE_THAT(outlineHigh.z, WithinAbs(high.z, 0.05));
}

TEST_CASE("the engines' fire shines even in the dark")
{
    SceneLight night;
    night.sunPosition = {0.0f, 0.0f, -1000.0f}; // straight ahead: the back is in shade
    const std::vector<Rgb> lit = litShip(ship(), ShipPose{}, night, {0.0f, 1.0f, 5.0f});
    float brightest = 0.0f;
    for (std::size_t i = 0; i < lit.size(); ++i) {
        if (ship().glows[i].blue > 0.0f) {
            brightest = std::max(brightest, lit[i].blue);
        }
    }
    REQUIRE(brightest > 0.9f);
}

TEST_CASE("a ship's pose turns its own frame into the scene")
{
    ShipPose pose;
    pose.position = {10.0f, 0.0f, 0.0f};
    pose.forward = {1.0f, 0.0f, 0.0f}; // pointing along +X
    pose.up = {0.0f, 1.0f, 0.0f};

    const Vec3 tip = pose.toScene({0.0f, 0.0f, -1.3f});
    REQUIRE_THAT(tip.x, WithinAbs(11.3, 1e-5));
    const Vec3 rightWing = pose.toScene({1.0f, 0.0f, 0.0f});
    REQUIRE_THAT(rightWing.z, WithinAbs(1.0, 1e-5)); // right of +X is +Z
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
            topAbove += fromAbove[i].red;
            topBelow += fromBelow[i].red;
        }
    }
    REQUIRE(topAbove > topBelow);
}
