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

TEST_CASE("a quarter turn round Y takes X to -Z")
{
    const Vec3 turned = rotated(Vec3{1.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f}, 1.5707963f);
    REQUIRE_THAT(turned.x, WithinAbs(0.0, 1e-6));
    REQUIRE_THAT(turned.y, WithinAbs(0.0, 1e-6));
    REQUIRE_THAT(turned.z, WithinAbs(-1.0, 1e-6));
}

TEST_CASE("a turn keeps the length, and the part along the axis")
{
    const Vec3 v{3.0f, -2.0f, 5.0f};
    const Vec3 axis{1.0f, 2.0f, 0.5f};
    const Vec3 turned = rotated(v, axis, 2.1f);
    REQUIRE_THAT(length(turned), WithinAbs(length(v), 1e-4));
    REQUIRE_THAT(dot(turned, normalized(axis)), WithinAbs(dot(v, normalized(axis)), 1e-4));
}

TEST_CASE("turning back undoes a turn")
{
    const Vec3 v{0.3f, 0.7f, -1.2f};
    const Vec3 axis{-0.4f, 0.1f, 0.9f};
    const Vec3 back = rotated(rotated(v, axis, 0.8f), axis, -0.8f);
    REQUIRE_THAT(back.x, WithinAbs(v.x, 1e-5));
    REQUIRE_THAT(back.y, WithinAbs(v.y, 1e-5));
    REQUIRE_THAT(back.z, WithinAbs(v.z, 1e-5));
}
