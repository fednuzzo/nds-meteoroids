#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/twinkle.h"

#include <cmath>
#include <random>

using Catch::Matchers::WithinAbs;

TEST_CASE("a twinkling star's light stays between its dimmest and full")
{
    const Twinkle twinkle{0.3f, 2.5f};
    for (int frame = 0; frame < 60 * 60; ++frame) {
        const float light = twinkleLight(twinkle, static_cast<float>(frame) / 60.0f);
        REQUIRE(light >= dimmestTwinkle - 1e-6f);
        REQUIRE(light <= 1.0f + 1e-6f);
    }
}

TEST_CASE("at the start of its rhythm a star shines fully, halfway it is dimmest")
{
    const Twinkle twinkle{0.0f, 2.0f};

    REQUIRE_THAT(twinkleLight(twinkle, 0.0f), WithinAbs(1.0, 1e-5));
    REQUIRE_THAT(twinkleLight(twinkle, 1.0f), WithinAbs(dimmestTwinkle, 1e-5));
}

TEST_CASE("the phase moves a star along its rhythm")
{
    // Starting halfway, the star starts at its dimmest.
    const Twinkle twinkle{0.5f, 2.0f};

    REQUIRE_THAT(twinkleLight(twinkle, 0.0f), WithinAbs(dimmestTwinkle, 1e-5));
}

TEST_CASE("the twinkle repeats every period")
{
    const Twinkle twinkle{0.17f, 3.0f};
    for (float seconds : {0.0f, 0.4f, 1.3f, 2.9f}) {
        REQUIRE_THAT(twinkleLight(twinkle, seconds + 3.0f),
            WithinAbs(twinkleLight(twinkle, seconds), 1e-4));
    }
}

TEST_CASE("the light changes gently from one frame to the next")
{
    // Even the fastest rhythm moves the light only a little in one frame:
    // a glow, not a blink.
    const Twinkle fastest{0.0f, shortestTwinklePeriod};
    const float frame = 1.0f / 60.0f;
    for (int i = 0; i < 600; ++i) {
        const float now = static_cast<float>(i) * frame;
        const float step = std::abs(twinkleLight(fastest, now + frame) - twinkleLight(fastest, now));
        REQUIRE(step < 0.03f);
    }
}

TEST_CASE("the twinkle stays smooth after hours of play")
{
    const Twinkle twinkle{0.25f, 2.0f};
    const float threeHours = 3.0f * 60.0f * 60.0f;

    // A quarter of the way into its rhythm the wave is at its middle.
    REQUIRE_THAT(twinkleLight(twinkle, threeHours),
        WithinAbs(dimmestTwinkle + (1.0f - dimmestTwinkle) / 2.0f, 1e-3));
}

TEST_CASE("random rhythms stay within their limits and repeat with the same seed")
{
    std::mt19937 first(77);
    std::mt19937 second(77);
    for (int i = 0; i < 200; ++i) {
        const Twinkle a = randomTwinkle(first);
        const Twinkle b = randomTwinkle(second);

        REQUIRE(a.phase >= 0.0f);
        REQUIRE(a.phase <= 1.0f);
        REQUIRE(a.period >= shortestTwinklePeriod);
        REQUIRE(a.period <= longestTwinklePeriod);
        REQUIRE(a.phase == b.phase);
        REQUIRE(a.period == b.period);
    }
}
