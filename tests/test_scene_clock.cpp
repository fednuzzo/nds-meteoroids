#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/scene_clock.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr double tolerance = 1e-6;

} // namespace

TEST_CASE("at normal speed the scene's time follows real time")
{
    SceneClock clock;

    REQUIRE_THAT(clock.advance(0.5f), WithinAbs(0.5, tolerance));
    REQUIRE_FALSE(clock.isPaused());
    REQUIRE_FALSE(clock.isSlowMotion());
}

TEST_CASE("while paused the scene's time does not move")
{
    SceneClock clock;
    clock.togglePause();

    REQUIRE(clock.isPaused());
    REQUIRE(clock.advance(1.0f) == 0.0f);
    REQUIRE(clock.elapsedSeconds() == 0.0f);

    clock.togglePause(); // resume
    REQUIRE_THAT(clock.advance(1.0f), WithinAbs(1.0, tolerance));
}

TEST_CASE("slow motion runs the scene's time at a quarter of the speed")
{
    SceneClock clock;
    clock.toggleSlowMotion();

    REQUIRE(clock.isSlowMotion());
    REQUIRE_THAT(clock.advance(1.0f), WithinAbs(0.25, tolerance));

    clock.toggleSlowMotion(); // back to normal
    REQUIRE_THAT(clock.advance(1.0f), WithinAbs(1.0, tolerance));
}

TEST_CASE("a single step moves the paused scene on by one frame, once")
{
    SceneClock clock;
    clock.togglePause();
    clock.requestStep();

    REQUIRE_THAT(clock.advance(1.0f), WithinAbs(SceneClock::stepSeconds, tolerance));
    REQUIRE(clock.advance(1.0f) == 0.0f); // stopped again
    REQUIRE(clock.isPaused());
}

TEST_CASE("a single step does nothing while the scene is running")
{
    SceneClock clock;
    clock.requestStep();

    // Runs at normal speed, with no extra frame added.
    REQUIRE_THAT(clock.advance(0.5f), WithinAbs(0.5, tolerance));

    // And the request is not kept for a later pause.
    clock.togglePause();
    REQUIRE(clock.advance(1.0f) == 0.0f);
}

TEST_CASE("a paused scene stays paused in slow motion, and steps one full frame")
{
    SceneClock clock;
    clock.toggleSlowMotion();
    clock.togglePause();

    REQUIRE(clock.advance(1.0f) == 0.0f);

    clock.requestStep();
    REQUIRE_THAT(clock.advance(1.0f), WithinAbs(SceneClock::stepSeconds, tolerance));
}

TEST_CASE("the clock adds up all the scene time that has passed")
{
    SceneClock clock;
    clock.advance(1.0f);       // 1.0
    clock.toggleSlowMotion();
    clock.advance(2.0f);       // + 0.5
    clock.togglePause();
    clock.advance(5.0f);       // + 0
    clock.requestStep();
    clock.advance(1.0f);       // + one frame

    REQUIRE_THAT(clock.elapsedSeconds(),
        WithinAbs(1.5 + SceneClock::stepSeconds, tolerance));
}
