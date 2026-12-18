#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/defended_world.h"

#include <algorithm>
#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float degrees = 3.14159265f / 180.0f;

DefendedWorld worldOf(float radiusKm)
{
    DefendedWorld world;
    world.radiusKm = radiusKm;
    return world;
}

// From an asteroid to a gas giant, 400 km below.
constexpr float sizesKm[] = {250.0f, 1738.0f, 3390.0f, 6371.0f, 69911.0f};

} // namespace

TEST_CASE("the larger the world, the more of the view it fills and the flatter its horizon")
{
    REQUIRE_THAT(2.0f * angularRadiusOf(worldOf(250.0f)) / degrees, WithinAbs(45.2, 0.5));
    REQUIRE_THAT(2.0f * angularRadiusOf(worldOf(1738.0f)) / degrees, WithinAbs(108.7, 0.5));
    REQUIRE_THAT(2.0f * angularRadiusOf(worldOf(6371.0f)) / degrees, WithinAbs(140.4, 0.5));
    for (std::size_t i = 1; i < std::size(sizesKm); ++i) {
        REQUIRE(angularRadiusOf(worldOf(sizesKm[i])) > angularRadiusOf(worldOf(sizesKm[i - 1])));
    }
}

TEST_CASE("whatever its size, the world lies below, its ground as far, its horizon under the gaze")
{
    const Vec3 centre{10.0f, 20.0f, 30.0f};
    for (const float radiusKm : sizesKm) {
        const DefendedWorld world = worldOf(radiusKm);
        const WorldPlace place = placeOf(world, centre);
        const Vec3 towards = place.centre - centre;
        REQUIRE(towards.y < 0.0f);
        const float toGround = length(towards) - place.radius;
        REQUIRE_THAT(toGround, WithinAbs(defended_world::groundDistance, 0.001 * length(towards)));

        // The nearest edge of the world to the level gaze, straight ahead.
        const float below = std::asin(-normalized(towards).y) - angularRadiusOf(world);
        REQUIRE(below <= defended_world::horizonBelowDegrees * degrees + 1e-3f);
        REQUIRE(below > 4.0f * degrees);
    }
}

TEST_CASE("craters are as deep as the Moon's: bowls when small, shallow when large")
{
    REQUIRE_THAT(craterDepthKm(5.0f), WithinAbs(1.0, 0.05));
    REQUIRE_THAT(craterDepthKm(100.0f), WithinAbs(4.2, 0.2));
    REQUIRE(craterDepthKm(5.0f) / 5.0f > 3.0f * craterDepthKm(100.0f) / 100.0f);
}

TEST_CASE("the same seed always gives the same ground, another seed another one")
{
    const MoonGround ground(1738.0f, 7);
    const MoonGround again(1738.0f, 7);
    const MoonGround other(1738.0f, 8);
    bool differs = false;
    for (int i = 0; i < 200; ++i) {
        const float turn = 0.1f * static_cast<float>(i);
        const Vec3 direction = normalized(Vec3{std::cos(turn), std::sin(0.37f * turn), std::sin(turn)});
        REQUIRE(ground.at(direction).heightKm == again.at(direction).heightKm);
        differs = differs || ground.at(direction).heightKm != other.at(direction).heightKm;
        // Never higher or deeper than the true Moon's, give or take.
        REQUIRE(std::abs(ground.at(direction).heightKm) < 15.0f);
    }
    REQUIRE(differs);
}

TEST_CASE("the ground has no steps: places next to each other are about as high")
{
    const MoonGround ground(1738.0f, 1969);
    for (int i = 0; i < 2000; ++i) {
        const float turn = 0.003f * static_cast<float>(i);
        const Vec3 here = normalized(Vec3{std::cos(turn), 0.4f, std::sin(turn)});
        const Vec3 next = normalized(Vec3{std::cos(turn + 1e-5f), 0.4f, std::sin(turn + 1e-5f)});
        REQUIRE(std::abs(ground.at(here).heightKm - ground.at(next).heightKm) < 0.1f);
    }
}

TEST_CASE("the cap reaches beyond the horizon, lit on the sun's side only")
{
    const DefendedWorld world = worldOf(1738.0f);
    const WorldPlace place = placeOf(world, {});
    const Vec3 up = normalized(place.centre * -1.0f);
    const std::vector<WorldSlice> cap = makeWorldCap(world, {}, {1.0f, 0.1f, 0.0f});
    REQUIRE(cap.size() == static_cast<std::size_t>(defended_world::slices));

    float lowest = 1.0f;
    float sunny = 0.0f;
    float shaded = 0.0f;
    int sunnyCount = 0;
    int shadedCount = 0;
    for (const WorldSlice& slice : cap) {
        REQUIRE(slice.points.size() == slice.colours.size());
        REQUIRE(slice.points.size() < 65536);
        for (std::size_t i = 0; i < slice.points.size(); ++i) {
            const Vec3 direction = normalized(slice.points[i] - place.centre);
            lowest = std::min(lowest, dot(direction, up));
            REQUIRE(slice.colours[i].red >= 0.0f);
            REQUIRE(slice.colours[i].red <= 1.0f);
            if (direction.x > 0.4f) {
                sunny += slice.colours[i].red;
                ++sunnyCount;
            } else if (direction.x < -0.4f) {
                shaded += slice.colours[i].red;
                ++shadedCount;
            }
        }
    }
    // As seen from 200 units higher, the most the ship can climb.
    const float fromHigh = place.radius / (place.radius + defended_world::groundDistance + 200.0f);
    REQUIRE(lowest < fromHigh);
    REQUIRE(sunny / static_cast<float>(sunnyCount) > 5.0f * shaded / static_cast<float>(shadedCount));
}

TEST_CASE("the cap's triangles face the sky, so none is missing from above")
{
    const DefendedWorld world = worldOf(1738.0f);
    const WorldPlace place = placeOf(world, {});
    const std::vector<WorldSlice> cap = makeWorldCap(world, {}, {0.0f, 1.0f, 0.0f});
    const WorldSlice& slice = cap.front();
    std::size_t outwards = 0;
    for (const auto& [a, b, c] : slice.triangles) {
        const Vec3 face = cross(slice.points[b] - slice.points[a], slice.points[c] - slice.points[a]);
        outwards += dot(face, slice.points[a] - place.centre) >= 0.0f ? 1 : 0;
    }
    REQUIRE(static_cast<double>(outwards) > 0.999 * static_cast<double>(slice.triangles.size()));
}
