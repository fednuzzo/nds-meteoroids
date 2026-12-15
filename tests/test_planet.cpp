#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/planet.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float radius = 25.0f;
const Vec3 centre{100.0f, 0.0f, 0.0f};

// A coarser planet than the scene's, quicker to build in a test.
const Planet& earth()
{
    static const Planet planet = makeEarthLikePlanet(centre, radius, 7, 4);
    return planet;
}

float brightness(Rgb colour)
{
    return colour.red + colour.green + colour.blue;
}

} // namespace

TEST_CASE("the sea is a smooth sphere of the planet's radius")
{
    for (const Vec3& point : earth().sea.points) {
        REQUIRE_THAT(length(point), WithinAbs(radius, 1e-3));
    }
}

TEST_CASE("the land rises above the sea in places and sinks below it in others")
{
    int above = 0;
    int below = 0;
    for (const Vec3& point : earth().land.points) {
        const float height = length(point) / radius - 1.0f;
        REQUIRE(std::abs(height) <= earthRelief * 1.2f + coastGap);
        (height > 0.0f ? above : below) += 1;
    }
    REQUIRE(above > 0);
    REQUIRE(below > 0);
    // More sea than land, like the Earth.
    REQUIRE(below > above);
}

TEST_CASE("land and sea are never almost at the same height")
{
    for (const Vec3& point : earth().land.points) {
        const float gap = std::abs(length(point) - radius) / radius;
        REQUIRE(gap >= coastGap * 0.999f);
    }
}

TEST_CASE("both spheres share the same triangles, and every point has a normal and a colour")
{
    const Planet& planet = earth();
    REQUIRE(planet.land.triangles.size() == planet.sea.triangles.size());
    REQUIRE(planet.land.normals.size() == planet.land.points.size());
    REQUIRE(planet.land.colours.size() == planet.land.points.size());
    REQUIRE(planet.sea.normals.size() == planet.sea.points.size());
    REQUIRE(planet.sea.colours.size() == planet.sea.points.size());
    for (const Vec3& normal : planet.land.normals) {
        REQUIRE_THAT(length(normal), WithinAbs(1.0, 1e-4));
    }
}

TEST_CASE("the land's normals point outwards")
{
    const Planet& planet = earth();
    for (std::size_t i = 0; i < planet.land.points.size(); ++i) {
        REQUIRE(dot(planet.land.normals[i], planet.land.points[i]) > 0.0f);
    }
}

TEST_CASE("the highest land is white, the sea is blue")
{
    const Planet& planet = earth();
    for (std::size_t i = 0; i < planet.land.points.size(); ++i) {
        const Vec3 point = planet.land.points[i];
        const bool polar = std::abs(point.y) / length(point) > 0.88f;
        const float height = length(point) / radius - 1.0f;
        if (!polar && height > earthRelief * 0.75f) {
            REQUIRE(planet.land.colours[i].blue > 0.9f);
        }
    }
    for (std::size_t i = 0; i < planet.sea.points.size(); ++i) {
        const bool polar = std::abs(planet.sea.points[i].y) / radius > 0.88f;
        if (!polar) {
            const Rgb colour = planet.sea.colours[i];
            REQUIRE(colour.blue > colour.red);
            REQUIRE(colour.blue > colour.green);
        }
    }
}

TEST_CASE("the side facing the sun is lit, the far side is dark")
{
    SceneLight light;
    light.sunPosition = centre + Vec3{450.0f, 0.0f, 0.0f};

    const Planet& planet = earth();
    const std::vector<Rgb> lit = litColours(planet.sea, planet.centre, light);
    float sunSide = 0.0f;
    float farSide = 0.0f;
    for (std::size_t i = 0; i < planet.sea.points.size(); ++i) {
        const float x = planet.sea.points[i].x / radius;
        if (x > 0.9f) {
            sunSide = std::max(sunSide, brightness(lit[i]));
        }
        if (x < -0.9f) {
            farSide = std::max(farSide, brightness(lit[i]));
        }
    }
    REQUIRE(sunSide > 3.0f * farSide);
}

TEST_CASE("after half a turn on itself, the planet shows the sun its other side")
{
    SceneLight light;
    light.sunPosition = centre + Vec3{450.0f, 0.0f, 0.0f};

    PlanetPose turned;
    turned.centre = centre;
    turned.spinAxis = {0.0f, 1.0f, 0.0f};
    turned.spinAngle = 3.14159265f;

    const Planet& planet = earth();
    const std::vector<Rgb> lit = litColours(planet.sea, turned, light);
    float ownSunSide = 0.0f; // the side that faced the sun before turning
    float ownFarSide = 0.0f;
    for (std::size_t i = 0; i < planet.sea.points.size(); ++i) {
        const float x = planet.sea.points[i].x / radius;
        if (x > 0.9f) {
            ownSunSide = std::max(ownSunSide, brightness(lit[i]));
        }
        if (x < -0.9f) {
            ownFarSide = std::max(ownFarSide, brightness(lit[i]));
        }
    }
    REQUIRE(ownFarSide > 3.0f * ownSunSide);
}

TEST_CASE("lit colours never go beyond full")
{
    SceneLight light;
    light.sunPosition = centre + Vec3{0.0f, 450.0f, 0.0f};
    light.intensity = 5.0f;
    for (const Rgb& colour : litColours(earth().land, earth().centre, light)) {
        REQUIRE(colour.red <= 1.0f);
        REQUIRE(colour.green <= 1.0f);
        REQUIRE(colour.blue <= 1.0f);
    }
}

TEST_CASE("the same seed gives the same planet")
{
    const Planet again = makeEarthLikePlanet(centre, radius, 7, 4);
    for (std::size_t i = 0; i < again.land.points.size(); ++i) {
        REQUIRE(again.land.points[i].x == earth().land.points[i].x);
        REQUIRE(again.land.points[i].y == earth().land.points[i].y);
        REQUIRE(again.land.points[i].z == earth().land.points[i].z);
    }
}

TEST_CASE("a planet's north lies on its spin axis, however far it has turned")
{
    PlanetPose pose;
    pose.spinAxis = normalized(Vec3{0.3f, 0.9f, -0.2f});
    for (float angle : {0.0f, 1.0f, 2.5f, 4.0f}) {
        pose.spinAngle = angle;
        const Vec3 north = turnedToWorld(pose, Vec3{0.0f, 1.0f, 0.0f});
        REQUIRE_THAT(dot(north, pose.spinAxis), WithinAbs(1.0, 1e-5));
    }
}

TEST_CASE("turning into the scene and back gives the same direction")
{
    PlanetPose pose;
    pose.spinAxis = normalized(Vec3{-0.2f, 0.95f, 0.25f});
    pose.spinAngle = 1.3f;
    const Vec3 direction{0.4f, -0.7f, 0.5f};
    const Vec3 back = turnedToOwn(pose, turnedToWorld(pose, direction));
    REQUIRE_THAT(back.x, WithinAbs(direction.x, 1e-5));
    REQUIRE_THAT(back.y, WithinAbs(direction.y, 1e-5));
    REQUIRE_THAT(back.z, WithinAbs(direction.z, 1e-5));
}
