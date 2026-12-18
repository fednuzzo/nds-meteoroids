#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/meteoroid.h"

#include <algorithm>

using Catch::Matchers::WithinAbs;

namespace {

constexpr std::array<MeteoroidSize, meteoroidSizeCount> sizes = {MeteoroidSize::Colossal,
    MeteoroidSize::Huge, MeteoroidSize::Large, MeteoroidSize::Medium, MeteoroidSize::Normal, MeteoroidSize::Small, MeteoroidSize::Tiny};

} // namespace

TEST_CASE("the seven sizes of meteoroid go from colossal down to tiny")
{
    for (std::size_t i = 1; i < sizes.size(); ++i) {
        REQUIRE(radiusOf(sizes[i]) < radiusOf(sizes[i - 1]));
    }
    REQUIRE(radiusOf(MeteoroidSize::Colossal) == 18.0f);
    REQUIRE(radiusOf(MeteoroidSize::Huge) == 10.0f);
    REQUIRE(radiusOf(MeteoroidSize::Large) == 6.0f);
    REQUIRE(radiusOf(MeteoroidSize::Tiny) == 1.4f);
}

TEST_CASE("a meteoroid's rock stays close to its size, lumpy but whole")
{
    for (MeteoroidSize size : sizes) {
        const float radius = radiusOf(size);
        for (unsigned int seed = 1; seed <= 8; ++seed) {
            const MeteoroidShape rock = makeMeteoroidShape(size, seed);
            // Finer for the hard ones, whose cracks are thin.
            const std::size_t points = size == MeteoroidSize::Colossal ? 10242
                : size == MeteoroidSize::Huge                         ? 2562
                                                                      : 642;
            REQUIRE(rock.points.size() == points);
            REQUIRE(rock.triangles.size() == 2 * points - 4);
            float nearest = radius * 10.0f;
            float farthest = 0.0f;
            for (const Vec3& point : rock.points) {
                nearest = std::min(nearest, length(point));
                farthest = std::max(farthest, length(point));
            }
            REQUIRE(nearest > 0.4f * radius);
            REQUIRE(farthest < 1.35f * radius);
            REQUIRE(farthest - nearest > 0.15f * radius); // not a smooth ball
        }
    }
}

TEST_CASE("a meteoroid's normals are of length 1 and face outwards, its triangles too")
{
    const MeteoroidShape rock = makeMeteoroidShape(MeteoroidSize::Large, 42);
    for (std::size_t i = 0; i < rock.points.size(); ++i) {
        REQUIRE_THAT(length(rock.normals[i]), WithinAbs(1.0, 1e-4));
        REQUIRE(dot(rock.normals[i], rock.points[i]) > 0.0f);
    }
    for (const auto& [a, b, c] : rock.triangles) {
        const Vec3 face = cross(rock.points[b] - rock.points[a], rock.points[c] - rock.points[a]);
        const Vec3 middle = (rock.points[a] + rock.points[b] + rock.points[c]) * (1.0f / 3.0f);
        REQUIRE(dot(face, middle) > 0.0f); // anticlockwise seen from outside
    }
}

TEST_CASE("the same seed grows the same rock, another seed another rock")
{
    const MeteoroidShape first = makeMeteoroidShape(MeteoroidSize::Normal, 7);
    const MeteoroidShape again = makeMeteoroidShape(MeteoroidSize::Normal, 7);
    const MeteoroidShape other = makeMeteoroidShape(MeteoroidSize::Normal, 8);
    REQUIRE(first.points == again.points);

    float difference = 0.0f;
    for (std::size_t i = 0; i < first.points.size(); ++i) {
        difference = std::max(difference, length(first.points[i] - other.points[i]));
    }
    REQUIRE(difference > 0.1f * radiusOf(MeteoroidSize::Normal));
}

TEST_CASE("a meteoroid is the colour of rock, grey to brown, never bright")
{
    for (unsigned int seed = 1; seed <= 8; ++seed) {
        const MeteoroidShape rock = makeMeteoroidShape(MeteoroidSize::Medium, seed);
        for (const Rgb& colour : rock.colours) {
            const float most = std::max({colour.red, colour.green, colour.blue});
            const float least = std::min({colour.red, colour.green, colour.blue});
            REQUIRE(least >= 0.0f);
            REQUIRE(most <= 0.7f);
            REQUIRE(most - least < 0.25f); // hardly any colour
        }
    }
}

TEST_CASE("the sun lights the side of a meteoroid that faces it")
{
    const MeteoroidShape rock = makeMeteoroidShape(MeteoroidSize::Large, 3);
    Meteoroid meteoroid = makeMeteoroid(1, MeteoroidSize::Large, 3, Vec3{0.0f, 0.0f, 0.0f});
    SceneLight light;
    light.sunPosition = {1000.0f, 0.0f, 0.0f};
    const std::vector<Rgb> lit = litColours(rock, meteoroid.pose(), light);

    float sunny = 0.0f;
    float shaded = 0.0f;
    for (std::size_t i = 0; i < rock.points.size(); ++i) {
        const Vec3 inScene = turnedToWorld(meteoroid.pose(), rock.normals[i]);
        if (inScene.x > 0.8f) {
            sunny = std::max(sunny, lit[i].red);
        }
        if (inScene.x < -0.8f) {
            shaded = std::max(shaded, lit[i].red);
        }
    }
    REQUIRE(sunny > 2.0f * shaded);
}

TEST_CASE("a meteoroid turns on itself with the scene's time, at its own pace")
{
    Meteoroid meteoroid = makeMeteoroid(1, MeteoroidSize::Small, 11, Vec3{});
    REQUIRE_THAT(length(meteoroid.spinAxis), WithinAbs(1.0, 1e-5));
    REQUIRE(meteoroid.spinSpeed > 0.0f);
    const float before = meteoroid.spinAngle;
    spin(meteoroid, 0.0f);
    REQUIRE(meteoroid.spinAngle == before);
    spin(meteoroid, 0.5f);
    REQUIRE(meteoroid.spinAngle != before);

    const Meteoroid other = makeMeteoroid(2, MeteoroidSize::Small, 12, Vec3{});
    REQUIRE(other.spinSpeed != meteoroid.spinSpeed);
}
