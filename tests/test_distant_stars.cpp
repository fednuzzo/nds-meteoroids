#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/distant_stars.h"

#include <array>
#include <cmath>
#include <vector>

using Catch::Matchers::WithinAbs;

namespace {

constexpr int starCount = 500;
constexpr float radius = 100.0f;
const Vec3 centre{};

std::vector<DistantStar> sky()
{
    return makeDistantStars(centre, radius, starCount, 2026);
}

} // namespace

TEST_CASE("the sky has the stars it was asked for")
{
    REQUIRE(sky().size() == starCount);
}

TEST_CASE("every star is at the same distance from the centre")
{
    for (const DistantStar& star : sky()) {
        REQUIRE_THAT(length(star.position - centre), WithinAbs(radius, 1e-3));
    }
}

TEST_CASE("the stars sit round the centre they were given")
{
    const Vec3 elsewhere{10.0f, -20.0f, 5.0f};
    for (const DistantStar& star : makeDistantStars(elsewhere, 30.0f, 50, 1)) {
        REQUIRE_THAT(length(star.position - elsewhere), WithinAbs(30.0, 1e-3));
    }
}

TEST_CASE("stars shine between faint and bright")
{
    for (const DistantStar& star : sky()) {
        REQUIRE(star.brightness >= 0.3f);
        REQUIRE(star.brightness <= 1.0f);
    }
}

TEST_CASE("the same seed always gives the same sky")
{
    const std::vector<DistantStar> first = sky();
    const std::vector<DistantStar> second = sky();

    for (std::size_t i = 0; i < first.size(); ++i) {
        REQUIRE(first[i].position.x == second[i].position.x);
        REQUIRE(first[i].position.y == second[i].position.y);
        REQUIRE(first[i].position.z == second[i].position.z);
        REQUIRE(first[i].brightness == second[i].brightness);
        REQUIRE(first[i].twinkle.phase == second[i].twinkle.phase);
        REQUIRE(first[i].twinkle.period == second[i].twinkle.period);
        REQUIRE(first[i].tint.red == second[i].tint.red);
        REQUIRE(first[i].tint.green == second[i].tint.green);
        REQUIRE(first[i].tint.blue == second[i].tint.blue);
    }
}

TEST_CASE("every distant star twinkles with a rhythm of its own")
{
    const std::vector<DistantStar> stars = sky();

    bool phasesDiffer = false;
    bool periodsDiffer = false;
    for (const DistantStar& star : stars) {
        REQUIRE(star.twinkle.phase >= 0.0f);
        REQUIRE(star.twinkle.phase <= 1.0f);
        REQUIRE(star.twinkle.period >= shortestTwinklePeriod);
        REQUIRE(star.twinkle.period <= longestTwinklePeriod);
        phasesDiffer = phasesDiffer || star.twinkle.phase != stars[0].twinkle.phase;
        periodsDiffer = periodsDiffer || star.twinkle.period != stars[0].twinkle.period;
    }
    REQUIRE(phasesDiffer);
    REQUIRE(periodsDiffer);
}

TEST_CASE("no part of the sky is empty or crowded")
{
    // Cut the sphere into its 8 octants, by the sign of x, y and z: each one
    // should hold close to an eighth of the stars.
    std::array<int, 8> perOctant{};
    for (const DistantStar& star : sky()) {
        const int octant = (star.position.x >= 0.0f ? 1 : 0)
            + (star.position.y >= 0.0f ? 2 : 0)
            + (star.position.z >= 0.0f ? 4 : 0);
        ++perOctant[static_cast<std::size_t>(octant)];
    }

    const double eighth = starCount / 8.0;
    for (int count : perOctant) {
        REQUIRE(count >= eighth * 0.8);
        REQUIRE(count <= eighth * 1.2);
    }
}

TEST_CASE("no two stars are squeezed together")
{
    // On an even layout the usual gap between neighbours is about
    // sqrt(4 pi / count) of the radius; no pair may come closer than a
    // small fraction of it.
    const std::vector<DistantStar> stars = sky();
    const float usualGap = radius * std::sqrt(4.0f * 3.14159265f / starCount);

    float closest = 1e9f;
    for (std::size_t i = 0; i < stars.size(); ++i) {
        for (std::size_t j = i + 1; j < stars.size(); ++j) {
            const float gap = length(stars[i].position - stars[j].position);
            if (gap < closest) {
                closest = gap;
            }
        }
    }
    REQUIRE(closest > usualGap * 0.1f);
}
