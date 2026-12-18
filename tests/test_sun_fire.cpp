#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/sun_fire.h"

#include <algorithm>
#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

float heatOn(const SunFire& fire, float distance, float turn)
{
    return fire.heatAt(distance * std::cos(turn), distance * std::sin(turn));
}

} // namespace

TEST_CASE("the fire is hottest in the sun's middle and has died out where its picture ends")
{
    const SunFire fire;
    REQUIRE(fire.heatAt(0.0f, 0.0f) > 0.95f);
    for (float turn = 0.0f; turn < 6.28f; turn += 0.05f) {
        REQUIRE(heatOn(fire, sun_fire::reach, turn) == 0.0f);
        REQUIRE(heatOn(fire, 0.98f * sun_fire::reach, turn) < 0.05f);
    }
}

TEST_CASE("the flames are tongues: some ways they reach far out, others they do not")
{
    const SunFire fire;
    float hottest = 0.0f;
    float coldest = 1.0f;
    for (float turn = 0.0f; turn < 6.28f; turn += 0.02f) {
        const float heat = heatOn(fire, 1.4f, turn);
        hottest = std::max(hottest, heat);
        coldest = std::min(coldest, heat);
    }
    REQUIRE(hottest > 0.4f);
    REQUIRE(coldest < 0.1f);
}

TEST_CASE("the sun has no edge: neither the heart nor the fire ever steps")
{
    const SunFire fire;
    for (float distance = 0.0f; distance < sun_fire::reach; distance += 0.01f) {
        REQUIRE(std::abs(heartAt(distance + 0.01f) - heartAt(distance)) < 0.03f);
        REQUIRE(std::abs(heatOn(fire, distance + 0.01f, 1.0f) - heatOn(fire, distance, 1.0f)) < 0.12f);
    }
    REQUIRE(heartAt(0.0f) == 1.0f);
    REQUIRE(heartAt(sun_fire::heartGone) == 0.0f);
    // The same just before and just after the full turn.
    REQUIRE_THAT(heatOn(fire, 1.2f, 0.0001f) - heatOn(fire, 1.2f, -0.0001f), WithinAbs(0.0, 0.01));
}

TEST_CASE("the hotter the fire the whiter, the cooler the redder")
{
    const Rgb cool = fireColour(0.3f);
    const Rgb warm = fireColour(0.7f);
    const Rgb hot = fireColour(1.0f);
    REQUIRE(cool.red > 4.0f * cool.green);
    REQUIRE(warm.red > warm.green);
    REQUIRE(warm.green > warm.blue);
    REQUIRE(hot.green > 0.85f);
    REQUIRE(hot.blue > 0.6f);
    REQUIRE(fireColour(0.0f).red == 0.0f);
}

TEST_CASE("the layers take over from each other without a jump, always as strong together")
{
    for (float seconds = 0.0f; seconds < 4.0f * sun_fire::lifeSeconds; seconds += 0.05f) {
        const std::vector<FireLayer> now = fireLayers(seconds);
        const std::vector<FireLayer> next = fireLayers(seconds + 1.0f / 60.0f);
        float together = 0.0f;
        for (std::size_t i = 0; i < now.size(); ++i) {
            together += now[i].strength;
            REQUIRE(now[i].size >= sun_fire::sizeAtBirth);
            REQUIRE(now[i].size <= sun_fire::sizeAtDeath);
            // Nothing fades quickly, and a layer is out of sight when it
            // starts again elsewhere.
            REQUIRE(std::abs(next[i].strength - now[i].strength) < 0.01f);
            if (next[i].size < now[i].size) {
                REQUIRE(now[i].strength < 0.001f);
            }
        }
        REQUIRE_THAT(together, WithinAbs(1.0, 1e-3));
    }
}
