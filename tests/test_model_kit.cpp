#include "game/model_kit.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <map>
#include <tuple>

using Catch::Matchers::WithinAbs;

namespace {

const Paint plain{{0.5f, 0.5f, 0.5f}};

ModelKit::Section square(float z, float half)
{
    return {{half, -half, z}, {half, half, z}, {-half, half, z}, {-half, -half, z}};
}

float volumeOf(const KitMesh& mesh)
{
    float volume = 0.0f;
    for (const auto& [a, b, c] : mesh.triangles) {
        volume += dot(mesh.points[static_cast<std::size_t>(a)],
                      cross(mesh.points[static_cast<std::size_t>(b)],
                          mesh.points[static_cast<std::size_t>(c)]))
            / 6.0f;
    }
    return volume;
}

// Whether every edge is shared by two faces, once each way.
bool isClosed(const KitMesh& mesh)
{
    using Place = std::tuple<long, long, long>;
    auto placeOf = [&](int i) {
        const Vec3 p = mesh.points[static_cast<std::size_t>(i)];
        return Place{std::lround(p.x * 10000.0f), std::lround(p.y * 10000.0f),
            std::lround(p.z * 10000.0f)};
    };
    std::map<std::pair<Place, Place>, int> edges;
    for (const auto& [a, b, c] : mesh.triangles) {
        ++edges[{placeOf(a), placeOf(b)}];
        ++edges[{placeOf(b), placeOf(c)}];
        ++edges[{placeOf(c), placeOf(a)}];
    }
    for (const auto& [edge, count] : edges) {
        const auto back = edges.find({edge.second, edge.first});
        if (back == edges.end() || back->second != count) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE("a skin stretched between two squares is a closed box, facing out either way round")
{
    for (const bool backwards : {false, true}) {
        ModelKit kit;
        kit.loft(backwards ? std::vector{square(2.0f, 1.0f), square(0.0f, 1.0f)}
                           : std::vector{square(0.0f, 1.0f), square(2.0f, 1.0f)},
            plain);
        const KitMesh box = kit.finish(30.0f);
        REQUIRE(isClosed(box));
        REQUIRE_THAT(volumeOf(box), WithinAbs(8.0, 1e-3));
        for (std::size_t i = 0; i < box.points.size(); ++i) {
            REQUIRE_THAT(length(box.normals[i]), WithinAbs(1.0, 1e-4));
            REQUIRE(dot(box.normals[i], box.points[i] - Vec3{0.0f, 0.0f, 1.0f}) > 0.0f);
        }
    }
}

TEST_CASE("a lathe turns a closed solid, smooth round and sharp at its ends")
{
    ModelKit kit;
    kit.lathe({3.0f, 0.0f, 0.0f}, {{0.0f, 1.0f, plain}, {2.0f, 1.0f, plain}}, 48);
    const KitMesh rod = kit.finish(30.0f);
    REQUIRE(isClosed(rod));
    REQUIRE_THAT(volumeOf(rod), WithinAbs(6.283, 0.03));
    for (std::size_t i = 0; i < rod.points.size(); ++i) {
        const Vec3 n = rod.normals[i];
        const bool side = std::abs(n.z) < 1e-3f;
        const bool end = std::abs(n.z) > 0.999f;
        REQUIRE((side || end)); // never halfway between the two
        if (side) {             // straight out from the axis
            const Vec3 out = normalized(Vec3{rod.points[i].x - 3.0f, rod.points[i].y, 0.0f});
            REQUIRE(dot(n, out) > 0.999f);
        }
    }
}

TEST_CASE("a half mirrored makes both sides, each facing out")
{
    ModelKit kit;
    kit.loft({square(0.0f, 1.0f), square(1.0f, 1.0f)}, plain); // stays as it is
    const std::size_t right = kit.mark();
    kit.lathe({5.0f, 0.0f, 0.0f}, {{0.0f, 1.0f, plain}, {1.0f, 0.0f, plain}}, 12);
    const float before = volumeOf(kit.finish(30.0f));
    kit.mirrorFrom(right);
    const KitMesh both = kit.finish(30.0f);
    REQUIRE(isClosed(both));
    REQUIRE_THAT(volumeOf(both) - before, WithinAbs(before - 4.0, 1e-3));
    float sum = 0.0f;
    for (const auto& [a, b, c] : both.triangles) {
        for (const int corner : {a, b, c}) {
            sum += both.points[static_cast<std::size_t>(corner)].x;
        }
    }
    REQUIRE_THAT(sum, WithinAbs(0.0, 1e-2));
}

TEST_CASE("a wing's section starts at its leading edge and is thicker above than below")
{
    const auto section = wingSection({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.1f, 0.0f});
    REQUIRE(section.size() == 13);
    float top = 0.0f;
    float bottom = 0.0f;
    for (const Vec3& p : section) {
        top = std::max(top, p.y);
        bottom = std::min(bottom, p.y);
    }
    REQUIRE_THAT(top, WithinAbs(0.1, 1e-6));
    REQUIRE_THAT(bottom, WithinAbs(-0.06, 1e-6));
    // The flap is at the back, on both sides, with a thin gap before it.
    for (int round = 0; round < 13; ++round) {
        const Vec3 from = section[static_cast<std::size_t>(round)];
        const Vec3 to = section[static_cast<std::size_t>((round + 1) % 13)];
        if (isFlap(round)) {
            REQUIRE(std::min(from.z, to.z) > 0.75f);
        }
        if (isFlapGap(round)) {
            REQUIRE(std::abs(from.z - to.z) < 0.02f);
        }
    }
}
