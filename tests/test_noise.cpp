#include <catch2/catch_test_macros.hpp>

#include "game/noise.h"

#include <cmath>

namespace {

// Points spread over a few units of space, to try the noise on.
Vec3 samplePoint(int i)
{
    return {0.37f * static_cast<float>(i % 17) - 2.1f,
        0.53f * static_cast<float>(i % 11) - 1.7f,
        0.29f * static_cast<float>(i % 23) + 0.4f};
}

} // namespace

TEST_CASE("the same seed always gives the same noise")
{
    const Noise first(42);
    const Noise second(42);
    for (int i = 0; i < 200; ++i) {
        REQUIRE(first.at(samplePoint(i)) == second.at(samplePoint(i)));
    }
}

TEST_CASE("different seeds give different noise")
{
    const Noise first(1);
    const Noise second(2);
    int different = 0;
    for (int i = 0; i < 200; ++i) {
        if (std::abs(first.at(samplePoint(i)) - second.at(samplePoint(i))) > 1e-3f) {
            ++different;
        }
    }
    REQUIRE(different > 150);
}

TEST_CASE("the noise and its layered sum stay between -1 and 1")
{
    const Noise noise(7);
    for (int i = 0; i < 2000; ++i) {
        const Vec3 point = samplePoint(i) * 3.1f;
        REQUIRE(noise.at(point) >= -1.0f);
        REQUIRE(noise.at(point) <= 1.0f);
        REQUIRE(noise.fractal(point, 5) >= -1.0f);
        REQUIRE(noise.fractal(point, 5) <= 1.0f);
    }
}

TEST_CASE("the noise changes gently from a point to its neighbour")
{
    const Noise noise(7);
    for (int i = 0; i < 500; ++i) {
        const Vec3 point = samplePoint(i);
        const Vec3 neighbour = point + Vec3{0.001f, 0.001f, 0.001f};
        REQUIRE(std::abs(noise.at(point) - noise.at(neighbour)) < 0.02f);
    }
}

TEST_CASE("the noise is not flat: it rises and falls")
{
    const Noise noise(7);
    float lowest = 1.0f;
    float highest = -1.0f;
    for (int i = 0; i < 2000; ++i) {
        const float value = noise.at(samplePoint(i) * 2.3f);
        lowest = std::min(lowest, value);
        highest = std::max(highest, value);
    }
    REQUIRE(lowest < -0.3f);
    REQUIRE(highest > 0.3f);
}
