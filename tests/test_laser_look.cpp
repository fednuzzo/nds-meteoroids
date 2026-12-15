#include <catch2/catch_test_macros.hpp>

#include "game/laser_look.h"

using namespace laser_look;

TEST_CASE("the muzzle flash starts full and fades out within its time, never coming back")
{
    REQUIRE(muzzleFlash(0.0f) == 1.0f);
    float before = muzzleFlash(0.0f);
    for (int step = 1; step <= 20; ++step) {
        const float now = muzzleFlash(flashSeconds * static_cast<float>(step) / 20.0f);
        REQUIRE(now <= before);
        before = now;
    }
    REQUIRE(muzzleFlash(flashSeconds) == 0.0f);
    REQUIRE(muzzleFlash(10.0f) == 0.0f);
    REQUIRE(muzzleFlash(-0.01f) == 0.0f);
}

TEST_CASE("the lasers are red, with a core lighter than their edge")
{
    REQUIRE(edgeColour.red > 4.0f * edgeColour.green);
    REQUIRE(edgeColour.red > 4.0f * edgeColour.blue);
    REQUIRE(glowTint.red > 4.0f * glowTint.green);
    REQUIRE(coreColour.green > edgeColour.green);
    REQUIRE(coreColour.blue > edgeColour.blue);
    REQUIRE(coreRadius < edgeRadius);
}

TEST_CASE("the laser's halo is wider than its rod, and spaced to look continuous")
{
    REQUIRE(glowSize > 4.0f * edgeRadius);
    REQUIRE(glowSpacing < glowSize);
}
