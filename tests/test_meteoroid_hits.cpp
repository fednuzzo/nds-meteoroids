#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/meteoroid_field.h"
#include "game/meteoroid_hits.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

Meteoroid meteoroidAt(Vec3 position, MeteoroidSize size = MeteoroidSize::Large)
{
    Meteoroid meteoroid = makeMeteoroid(1, size, 77, position);
    meteoroid.velocity = Vec3{0.0f, 0.0f, -1.0f} * speedOf(size);
    return meteoroid;
}

float degreesBetween(Vec3 a, Vec3 b)
{
    const float cosine = std::clamp(dot(normalized(a), normalized(b)), -1.0f, 1.0f);
    return std::acos(cosine) * 180.0f / std::numbers::pi_v<float>;
}

} // namespace

TEST_CASE("a laser hits a meteoroid it passes through, even just grazing it, and misses one it passes by")
{
    const Meteoroid rock = meteoroidAt({0.0f, 0.0f, -30.0f}); // radius 6
    // Straight through the middle.
    REQUIRE(laserHits({0.0f, 0.0f, -20.0f}, {0.0f, 0.0f, -40.0f}, rock));
    // Grazing: 5.9 off its centre.
    REQUIRE(laserHits({5.9f, 0.0f, -20.0f}, {5.9f, 0.0f, -40.0f}, rock));
    // Passing by: 6.5 off its centre.
    REQUIRE_FALSE(laserHits({6.5f, 0.0f, -20.0f}, {6.5f, 0.0f, -40.0f}, rock));
    // Short of it: the sweep ends before it.
    REQUIRE_FALSE(laserHits({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -20.0f}, rock));
}

TEST_CASE("a fast laser cannot jump over a tiny meteoroid in one frame")
{
    const Meteoroid tiny = meteoroidAt({0.0f, 0.0f, -30.0f}, MeteoroidSize::Tiny); // radius 1.4
    // A laser's tail before the frame and its head after: the meteoroid is
    // between them, touched by neither end.
    const Laser laser{.head = {0.0f, 0.0f, -40.0f}, .direction = {0.0f, 0.0f, -1.0f},
        .flown = 30.0f, .previousHead = {0.0f, 0.0f, -22.0f}};
    REQUIRE(length(laser.head - tiny.position) > radiusOf(MeteoroidSize::Tiny));
    REQUIRE(length(laser.tail() - tiny.position) > radiusOf(MeteoroidSize::Tiny));
    REQUIRE(length(laser.sweptFrom() - tiny.position) > radiusOf(MeteoroidSize::Tiny));
    REQUIRE(length(laser.previousHead - tiny.position) > radiusOf(MeteoroidSize::Tiny));
    REQUIRE(laserHits(laser.sweptFrom(), laser.head, tiny));
}

TEST_CASE("each level breaks a meteoroid as many times as it says, and the last size hit vanishes")
{
    // Easy: large → two medium; a medium one hit vanishes.
    REQUIRE(breaksApart(MeteoroidSize::Large, Difficulty::Easy));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Medium, Difficulty::Easy));
    // Normal: down to the normal ones.
    REQUIRE(breaksApart(MeteoroidSize::Medium, Difficulty::Normal));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Normal, Difficulty::Normal));
    // Hard: down to the small ones.
    REQUIRE(breaksApart(MeteoroidSize::Normal, Difficulty::Hard));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Small, Difficulty::Hard));
    // Extreme: down to the tiny ones, which never break.
    REQUIRE(breaksApart(MeteoroidSize::Small, Difficulty::Extreme));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Tiny, Difficulty::Extreme));

    const Meteoroid large = meteoroidAt({0.0f, 0.0f, -30.0f});
    const std::vector<Meteoroid> pieces = splitOf(large, Difficulty::Easy, 5);
    REQUIRE(pieces.size() == 2);
    for (const Meteoroid& piece : pieces) {
        REQUIRE(piece.size == MeteoroidSize::Medium);
        REQUIRE(splitOf(piece, Difficulty::Easy, 6).empty());
    }
}

TEST_CASE("the two pieces fly off on either side of the meteoroid's way, at the speed of their size, each a rock of its own")
{
    Meteoroid medium = meteoroidAt({3.0f, -2.0f, -30.0f}, MeteoroidSize::Medium);
    medium.velocity = normalized(Vec3{1.0f, 0.5f, -1.0f}) * speedOf(MeteoroidSize::Medium);
    for (unsigned int seed = 1; seed <= 50; ++seed) {
        const std::vector<Meteoroid> pieces = splitOf(medium, Difficulty::Normal, seed);
        REQUIRE(pieces.size() == 2);
        const Meteoroid& one = pieces[0];
        const Meteoroid& other = pieces[1];
        for (const Meteoroid& piece : pieces) {
            REQUIRE(piece.size == MeteoroidSize::Normal);
            REQUIRE_THAT(length(piece.velocity), WithinAbs(speedOf(MeteoroidSize::Normal), 1e-4));
            const float off = degreesBetween(piece.velocity, medium.velocity);
            REQUIRE(off >= meteoroid_split::spreadDegrees - meteoroid_split::spreadJitterDegrees - 0.01f);
            REQUIRE(off <= meteoroid_split::spreadDegrees + meteoroid_split::spreadJitterDegrees + 0.01f);
            // Near where the meteoroid was.
            REQUIRE(length(piece.position - medium.position) < radiusOf(MeteoroidSize::Medium));
        }
        // On opposite sides: they move apart.
        REQUIRE(degreesBetween(one.velocity, other.velocity) > 2.0f * 20.0f);
        REQUIRE(dot(one.position - other.position, one.velocity - other.velocity) > 0.0f);
        REQUIRE(one.seed != other.seed);
        REQUIRE(one.seed != medium.seed);
    }
}

TEST_CASE("the pieces keep whether the meteoroid had entered the sphere and got past")
{
    Meteoroid large = meteoroidAt({0.0f, 0.0f, -80.0f});
    large.entered = true;
    large.gotPast = true;
    large.visibility = 0.5f;
    for (const Meteoroid& piece : splitOf(large, Difficulty::Normal, 9)) {
        REQUIRE(piece.entered);
        REQUIRE(piece.gotPast);
        REQUIRE(piece.visibility == 0.5f);
    }
}

TEST_CASE("it takes 3, 7, 15 or 31 hits to destroy a large meteoroid and all its pieces")
{
    REQUIRE(hitsToClear(MeteoroidSize::Large, Difficulty::Easy) == 3);
    REQUIRE(hitsToClear(MeteoroidSize::Large, Difficulty::Normal) == 7);
    REQUIRE(hitsToClear(MeteoroidSize::Large, Difficulty::Hard) == 15);
    REQUIRE(hitsToClear(MeteoroidSize::Large, Difficulty::Extreme) == 31);
    // The last size of the level simply vanishes: one hit.
    REQUIRE(hitsToClear(MeteoroidSize::Normal, Difficulty::Normal) == 1);
}

TEST_CASE("the pieces of a slow meteoroid are slow too, whatever their size")
{
    Meteoroid slow = makeMeteoroid(1, MeteoroidSize::Large, 5, {0.0f, 0.0f, -30.0f});
    slow.slow = true;
    slow.velocity = {meteoroid_field::slowSpeed, 0.0f, 0.0f};
    REQUIRE(paceOf(slow) == meteoroid_field::slowSpeed);
    for (const Meteoroid& piece : splitOf(slow, Difficulty::Normal, 9)) {
        REQUIRE(piece.slow);
        REQUIRE_THAT(length(piece.velocity), Catch::Matchers::WithinAbs(meteoroid_field::slowSpeed, 1e-4));
    }
    // An ordinary one's pieces fly at the speed of their size, as before.
    slow.slow = false;
    for (const Meteoroid& piece : splitOf(slow, Difficulty::Normal, 9)) {
        REQUIRE_FALSE(piece.slow);
        REQUIRE_THAT(length(piece.velocity),
            Catch::Matchers::WithinAbs(speedOf(MeteoroidSize::Medium), 1e-4));
    }
}
