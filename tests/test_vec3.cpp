#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/vec3.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("vectors add and subtract axis by axis")
{
    const Vec3 sum = Vec3{1.0f, 2.0f, 3.0f} + Vec3{10.0f, 20.0f, 30.0f};
    REQUIRE(sum.x == 11.0f);
    REQUIRE(sum.y == 22.0f);
    REQUIRE(sum.z == 33.0f);

    const Vec3 difference = Vec3{10.0f, 20.0f, 30.0f} - Vec3{1.0f, 2.0f, 3.0f};
    REQUIRE(difference.x == 9.0f);
    REQUIRE(difference.y == 18.0f);
    REQUIRE(difference.z == 27.0f);
}

TEST_CASE("a vector times a number grows on every axis")
{
    const Vec3 doubled = Vec3{1.0f, -2.0f, 3.0f} * 2.0f;
    REQUIRE(doubled.x == 2.0f);
    REQUIRE(doubled.y == -4.0f);
    REQUIRE(doubled.z == 6.0f);
}

TEST_CASE("the length of a vector is its distance from the centre")
{
    REQUIRE_THAT(length(Vec3{3.0f, 4.0f, 0.0f}), WithinAbs(5.0, 1e-6));
}

TEST_CASE("a normalized vector keeps its direction and has length 1")
{
    const Vec3 unit = normalized(Vec3{0.0f, 0.0f, -7.0f});
    REQUIRE_THAT(unit.z, WithinAbs(-1.0, 1e-6));
    REQUIRE_THAT(length(unit), WithinAbs(1.0, 1e-6));
}

TEST_CASE("normalizing a zero vector gives a zero vector")
{
    const Vec3 unit = normalized(Vec3{});
    REQUIRE(length(unit) == 0.0f);
}

TEST_CASE("the cross product of X and Y is Z")
{
    const Vec3 z = cross(Vec3{1.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    REQUIRE(z.x == 0.0f);
    REQUIRE(z.y == 0.0f);
    REQUIRE(z.z == 1.0f);
}
