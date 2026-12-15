#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/sphere_mesh.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("an icosahedron has 12 points and 20 triangles")
{
    const SphereMesh mesh = makeSphereMesh(0);
    REQUIRE(mesh.points.size() == 12);
    REQUIRE(mesh.triangles.size() == 20);
}

TEST_CASE("each split turns every triangle into four, sharing the new points")
{
    REQUIRE(makeSphereMesh(1).triangles.size() == 80);
    REQUIRE(makeSphereMesh(1).points.size() == 42);
    REQUIRE(makeSphereMesh(2).points.size() == 162);

    const SphereMesh fine = makeSphereMesh(5);
    REQUIRE(fine.triangles.size() == 20480);
    REQUIRE(fine.points.size() == 10242);
    REQUIRE(fine.points.size() < 65536); // raylib's limit for indices
}

TEST_CASE("every point lies on the sphere of radius 1")
{
    for (const Vec3& point : makeSphereMesh(3).points) {
        REQUIRE_THAT(length(point), WithinAbs(1.0, 1e-5));
    }
}

TEST_CASE("every triangle faces outwards and names real points")
{
    const SphereMesh mesh = makeSphereMesh(3);
    for (const auto& [a, b, c] : mesh.triangles) {
        REQUIRE(a < mesh.points.size());
        REQUIRE(b < mesh.points.size());
        REQUIRE(c < mesh.points.size());
        const Vec3 pa = mesh.points[a];
        const Vec3 pb = mesh.points[b];
        const Vec3 pc = mesh.points[c];
        const Vec3 facing = cross(pb - pa, pc - pa);
        REQUIRE(dot(facing, pa + pb + pc) > 0.0f);
    }
}
