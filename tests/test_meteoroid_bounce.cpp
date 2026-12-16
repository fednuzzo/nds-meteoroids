#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/meteoroid_bounce.h"
#include "game/meteoroid_field.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

// A meteoroid of `size` at `position`, flying along `way` at its speed.
Meteoroid flying(MeteoroidSize size, Vec3 position, Vec3 way)
{
    Meteoroid meteoroid = makeMeteoroid(1, size, 5, position);
    meteoroid.velocity = normalized(way) * speedOf(size);
    return meteoroid;
}

float degreesBetween(Vec3 a, Vec3 b)
{
    const float cosine = std::clamp(dot(normalized(a), normalized(b)), -1.0f, 1.0f);
    return std::acos(cosine) * 180.0f / std::numbers::pi_v<float>;
}

} // namespace

TEST_CASE("two meteoroids touch when their centres are nearer than their radii summed")
{
    // Two large ones, radius 6 each: they touch nearer than 12.
    const Meteoroid a = flying(MeteoroidSize::Large, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    REQUIRE(touching(a, flying(MeteoroidSize::Large, {11.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})));
    REQUIRE_FALSE(touching(a, flying(MeteoroidSize::Large, {13.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})));
    // A large and a tiny one: 6 + 1.4.
    REQUIRE(touching(a, flying(MeteoroidSize::Tiny, {0.0f, 7.0f, 0.0f}, {1.0f, 0.0f, 0.0f})));
    REQUIRE_FALSE(touching(a, flying(MeteoroidSize::Tiny, {0.0f, 7.8f, 0.0f}, {1.0f, 0.0f, 0.0f})));
}

TEST_CASE("two meteoroids meeting head on bounce back, each at the speed of its size, and no longer overlap")
{
    Meteoroid a = flying(MeteoroidSize::Large, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    Meteoroid b = flying(MeteoroidSize::Medium, {10.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    REQUIRE(bounce(a, b));

    REQUIRE(a.velocity.x < 0.0f); // back the way it came
    REQUIRE(b.velocity.x > 0.0f);
    REQUIRE_THAT(length(a.velocity), WithinAbs(speedOf(MeteoroidSize::Large), 1e-4));
    REQUIRE_THAT(length(b.velocity), WithinAbs(speedOf(MeteoroidSize::Medium), 1e-4));
    REQUIRE_FALSE(touching(a, b));
    REQUIRE_THAT(length(b.position - a.position),
        WithinAbs(radiusOf(MeteoroidSize::Large) + radiusOf(MeteoroidSize::Medium), 1e-3));
    // The heavier one was pushed apart the less.
    REQUIRE(std::abs(a.position.x) < std::abs(b.position.x - 10.0f));
}

TEST_CASE("in a glancing knock, a large meteoroid turns less than a tiny one")
{
    // They cross at right angles and meet off-centre.
    Meteoroid large = flying(MeteoroidSize::Large, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    Meteoroid tiny = flying(MeteoroidSize::Tiny, {5.0f, 4.0f, 0.0f}, {0.0f, -1.0f, 0.0f});
    const Vec3 largeBefore = large.velocity;
    const Vec3 tinyBefore = tiny.velocity;
    REQUIRE(bounce(large, tiny));

    const float largeTurned = degreesBetween(largeBefore, large.velocity);
    const float tinyTurned = degreesBetween(tinyBefore, tiny.velocity);
    REQUIRE(largeTurned < tinyTurned);
    REQUIRE(largeTurned < 10.0f); // the tiny one weighs next to nothing against it
    REQUIRE_THAT(length(tiny.velocity), WithinAbs(speedOf(MeteoroidSize::Tiny), 1e-4));
}

TEST_CASE("two meteoroids already moving apart do not bounce, even overlapping")
{
    // Like the two pieces of a meteoroid just broken.
    Meteoroid a = flying(MeteoroidSize::Medium, {0.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, -2.0f});
    Meteoroid b = flying(MeteoroidSize::Medium, {3.0f, 0.0f, 0.0f}, {1.0f, 0.0f, -2.0f});
    const Meteoroid aBefore = a;
    const Meteoroid bBefore = b;
    REQUIRE(touching(a, b));
    REQUIRE_FALSE(bounce(a, b));
    REQUIRE(a.velocity == aBefore.velocity);
    REQUIRE(b.position == bBefore.position);

    // Nor do two that do not touch.
    Meteoroid far = flying(MeteoroidSize::Large, {50.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    REQUIRE_FALSE(bounce(a, far));
}

TEST_CASE("after a bounce the two do not bounce again on the next knock check")
{
    Meteoroid a = flying(MeteoroidSize::Normal, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    Meteoroid b = flying(MeteoroidSize::Normal, {6.0f, 0.5f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    REQUIRE(bounce(a, b));
    REQUIRE_FALSE(bounce(a, b)); // now moving apart
}

TEST_CASE("a meteoroid bounces off a sphere that does not move, like a ball off a wall")
{
    const Vec3 centre{0.0f, 0.0f, 0.0f};
    // Coming straight at it: it goes straight back, at the speed of its size.
    Meteoroid head = flying(MeteoroidSize::Normal, {5.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    REQUIRE(bounceOffSphere(head, centre, 2.5f));
    REQUIRE(head.velocity.x > 0.0f);
    REQUIRE_THAT(length(head.velocity), WithinAbs(speedOf(MeteoroidSize::Normal), 1e-4));
    REQUIRE_THAT(length(head.position - centre), WithinAbs(2.5 + radiusOf(MeteoroidSize::Normal), 1e-4));

    // At a slant: the part along the surface stays, the part into it turns.
    Meteoroid slant = flying(MeteoroidSize::Small, {0.0f, 4.0f, 0.0f}, {1.0f, -1.0f, 0.0f});
    REQUIRE(bounceOffSphere(slant, centre, 2.5f));
    REQUIRE(slant.velocity.x > 0.0f);
    REQUIRE(slant.velocity.y > 0.0f);
    REQUIRE_THAT(slant.velocity.x, WithinAbs(slant.velocity.y, 1e-4));

    // Moving away, or out of reach: nothing happens.
    Meteoroid away = flying(MeteoroidSize::Normal, {4.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
    REQUIRE_FALSE(bounceOffSphere(away, centre, 2.5f));
    Meteoroid far = flying(MeteoroidSize::Normal, {20.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    REQUIRE_FALSE(bounceOffSphere(far, centre, 2.5f));
}

TEST_CASE("a sphere that runs into a slower meteoroid from behind knocks it too")
{
    // The meteoroid drifts away at 3; the sphere chases it at 10.
    Meteoroid ahead = flying(MeteoroidSize::Large, {0.0f, 0.0f, -8.0f}, {0.0f, 0.0f, -1.0f});
    ahead.velocity = Vec3{0.0f, 0.0f, -3.0f};
    REQUIRE_FALSE(bounceOffSphere(ahead, {0.0f, 0.0f, 0.0f}, 2.5f)); // a sphere standing still: no knock
    REQUIRE(bounceOffSphere(ahead, {0.0f, 0.0f, 0.0f}, 2.5f, {0.0f, 0.0f, -10.0f}));
    REQUIRE(ahead.velocity.z < -3.0f); // knocked on ahead, at the speed of its size
    REQUIRE_THAT(length(ahead.velocity), WithinAbs(speedOf(MeteoroidSize::Large), 1e-4));
}

TEST_CASE("a slow meteoroid stays slow after a bounce")
{
    Meteoroid slow = makeMeteoroid(1, MeteoroidSize::Large, 3, {0.0f, 0.0f, 0.0f});
    slow.slow = true;
    slow.velocity = {meteoroid_field::slowSpeed, 0.0f, 0.0f};
    Meteoroid other = makeMeteoroid(2, MeteoroidSize::Small, 4,
        {radiusOf(MeteoroidSize::Large) + radiusOf(MeteoroidSize::Small) - 0.2f, 0.0f, 0.0f});
    other.velocity = {-speedOf(MeteoroidSize::Small), 0.0f, 0.0f};
    REQUIRE(bounce(slow, other));
    REQUIRE_THAT(length(slow.velocity), Catch::Matchers::WithinAbs(meteoroid_field::slowSpeed, 1e-4));
    REQUIRE_THAT(length(other.velocity), Catch::Matchers::WithinAbs(speedOf(MeteoroidSize::Small), 1e-4));
}
