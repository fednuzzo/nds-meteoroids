#include "game/nds88.h"
#include "game/ship_view_point.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

using Catch::Matchers::WithinAbs;

namespace {

const KitMesh& ship()
{
    static const KitMesh mesh = makeNds88();
    return mesh;
}

} // namespace

TEST_CASE("the NDS88 is 13 metres long and 10 wide, its tip forward in the middle")
{
    float left = 0.0f;
    float right = 0.0f;
    Vec3 tip{};
    float back = -10.0f;
    for (const Vec3& p : ship().points) {
        left = std::min(left, p.x);
        right = std::max(right, p.x);
        back = std::max(back, p.z);
        if (p.z < tip.z) {
            tip = p;
        }
    }
    REQUIRE_THAT(tip.z, WithinAbs(-0.5 * nds88::length, 1e-4));
    REQUIRE(std::abs(tip.x) < 0.01f);
    REQUIRE_THAT(right, WithinAbs(nds88::halfSpan, 1e-4));
    REQUIRE_THAT(left, WithinAbs(-nds88::halfSpan, 1e-4));
    REQUIRE_THAT(back, WithinAbs(0.5 * nds88::length, 0.05));
}

TEST_CASE("the NDS88 is an arrowhead: the farther back, the wider")
{
    // Without the guns, which reach ahead of the wings.
    auto widthUpTo = [](float z) {
        float width = 0.0f;
        for (const Vec3& p : ship().points) {
            const bool gun = std::abs(std::abs(p.x) - nds88::gunMuzzle.x) < 0.06f;
            if (p.z <= z && !gun) {
                width = std::max(width, std::abs(p.x));
            }
        }
        return width;
    };
    REQUIRE(widthUpTo(-1.1f) < 0.05f);
    REQUIRE(widthUpTo(-0.5f) < 0.2f);
    REQUIRE(widthUpTo(0.3f) < 0.55f);
    REQUIRE(widthUpTo(1.1f) > 0.9f);
}

TEST_CASE("the NDS88's left side mirrors its right one")
{
    std::set<std::tuple<long, long, long>> places;
    auto placeOf = [](Vec3 p) {
        return std::tuple{std::lround(p.x * 1000.0f), std::lround(p.y * 1000.0f),
            std::lround(p.z * 1000.0f)};
    };
    for (const Vec3& p : ship().points) {
        places.insert(placeOf(p));
    }
    int missing = 0;
    for (const Vec3& p : ship().points) {
        missing += places.contains(placeOf({-p.x, p.y, p.z})) ? 0 : 1;
    }
    // Round things turned on a lathe may fall a hair's breadth aside.
    REQUIRE(missing < static_cast<int>(ship().points.size()) / 50);
}

TEST_CASE("the NDS88's faces are wound the way their normals point")
{
    REQUIRE(ship().normals.size() == ship().points.size());
    REQUIRE(ship().colours.size() == ship().points.size());
    REQUIRE(ship().glows.size() == ship().points.size());
    REQUIRE(ship().points.size() < 65536); // the game's meshes count no further
    for (const auto& [a, b, c] : ship().triangles) {
        const Vec3 p = ship().points[static_cast<std::size_t>(a)];
        const Vec3 q = ship().points[static_cast<std::size_t>(b)];
        const Vec3 r = ship().points[static_cast<std::size_t>(c)];
        for (const int corner : {a, b, c}) {
            const Vec3 normal = ship().normals[static_cast<std::size_t>(corner)];
            REQUIRE_THAT(length(normal), WithinAbs(1.0, 1e-3));
            REQUIRE(dot(normal, cross(q - p, r - p)) > 0.0f);
        }
    }
}

TEST_CASE("the NDS88's tip and the mouths of its guns are in the player's sight")
{
    const ViewPoint view = viewPointOf(ShipPose{});
    const float halfView = std::tan(0.5f * ship_view::verticalFieldOfViewDegrees * 0.0174533f);
    const Vec3 left{-nds88::gunMuzzle.x, nds88::gunMuzzle.y, nds88::gunMuzzle.z};
    for (const Vec3& place : {Vec3{0.0f, -0.05f, -0.5f * nds88::length}, nds88::gunMuzzle, left}) {
        const Vec3 to = place - view.eye;
        const float ahead = dot(to, view.forward);
        REQUIRE(ahead > 0.0f);
        REQUIRE(std::abs(to.y) / ahead < halfView);
    }
}

TEST_CASE("only the NDS88's engines have a light of their own, at the back")
{
    int glowing = 0;
    for (std::size_t i = 0; i < ship().points.size(); ++i) {
        if (ship().glows[i].blue > 0.0f) {
            ++glowing;
            REQUIRE(ship().points[i].z > 1.1f);
            REQUIRE(std::abs(ship().points[i].x) > 0.15f);
        }
    }
    REQUIRE(glowing > 0);
}
