#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/sun_light.h"

using Catch::Matchers::WithinAbs;

namespace {

SceneLight sunOnTheRight()
{
    SceneLight light;
    light.sunPosition = {450.0f, 0.0f, 0.0f};
    light.sunColour = {1.0f, 0.9f, 0.8f};
    light.intensity = 1.0f;
    light.ambient = 0.1f;
    return light;
}

} // namespace

TEST_CASE("the direction towards the sun has length 1 and points at the sun")
{
    const SceneLight light = sunOnTheRight();
    const Vec3 direction = directionToSun(light, {0.0f, 0.0f, 0.0f});

    REQUIRE_THAT(length(direction), WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(direction.x, WithinAbs(1.0, 1e-6));

    // From a point beyond the sun, the sun is the other way.
    REQUIRE(directionToSun(light, {900.0f, 0.0f, 0.0f}).x < 0.0f);
}

TEST_CASE("a surface facing the sun gets all of its light, plus the ambient")
{
    const SceneLight light = sunOnTheRight();
    const Rgb lit = lightAt(light, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});

    REQUIRE_THAT(lit.red, WithinAbs(0.1 + 1.0, 1e-5));
    REQUIRE_THAT(lit.green, WithinAbs(0.1 + 0.9, 1e-5));
    REQUIRE_THAT(lit.blue, WithinAbs(0.1 + 0.8, 1e-5));
}

TEST_CASE("a surface turned away from the sun gets the ambient light only")
{
    const SceneLight light = sunOnTheRight();
    const Rgb dark = lightAt(light, {0.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});

    REQUIRE_THAT(dark.red, WithinAbs(0.1, 1e-6));
    REQUIRE_THAT(dark.green, WithinAbs(0.1, 1e-6));
    REQUIRE_THAT(dark.blue, WithinAbs(0.1, 1e-6));
}

TEST_CASE("a surface seen edge-on by the sun gets the ambient light only, and halfway gets half")
{
    const SceneLight light = sunOnTheRight();

    const Rgb edgeOn = lightAt(light, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f});
    REQUIRE_THAT(edgeOn.red, WithinAbs(0.1, 1e-5));

    // Tilted by 60 degrees from the sun: cos 60 = 1/2 of its light.
    const Rgb tilted = lightAt(light, {0.0f, 0.0f, 0.0f}, {0.5f, 0.8660254f, 0.0f});
    REQUIRE_THAT(tilted.red, WithinAbs(0.1 + 0.5, 1e-4));
}

TEST_CASE("a stronger sun gives more light, the ambient stays the same")
{
    SceneLight light = sunOnTheRight();
    light.intensity = 2.0f;

    const Rgb lit = lightAt(light, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    const Rgb dark = lightAt(light, {0.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});

    REQUIRE_THAT(lit.red, WithinAbs(0.1 + 2.0, 1e-5));
    REQUIRE_THAT(dark.red, WithinAbs(0.1, 1e-6));
}

TEST_CASE("colours mix with light channel by channel")
{
    const Rgb surface{0.5f, 1.0f, 0.0f};
    const Rgb light{1.0f, 0.5f, 1.0f};
    const Rgb seen = surface * light;

    REQUIRE(seen.red == 0.5f);
    REQUIRE(seen.green == 0.5f);
    REQUIRE(seen.blue == 0.0f);
}

TEST_CASE("the glint is strongest where the surface mirrors the sun into the eye")
{
    SceneLight light;
    light.sunPosition = {0.0f, 1000.0f, 0.0f};
    const Vec3 up{0.0f, 1.0f, 0.0f};

    const float mirrored = shineAt(light, {}, up, {0.0f, 50.0f, 0.0f}, 32.0f);
    const float aside = shineAt(light, {}, up, {50.0f, 10.0f, 0.0f}, 32.0f);
    REQUIRE_THAT(mirrored, WithinAbs(1.0, 1e-3));
    REQUIRE(aside < 0.2f * mirrored);
}

TEST_CASE("no glint on a surface turned away from the sun")
{
    SceneLight light;
    light.sunPosition = {0.0f, 1000.0f, 0.0f};
    const Vec3 down{0.0f, -1.0f, 0.0f};
    REQUIRE(shineAt(light, {}, down, {0.0f, -50.0f, 0.0f}, 32.0f) == 0.0f);
}
