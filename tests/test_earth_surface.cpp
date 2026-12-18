#include "game/earth_surface.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <vector>

using Catch::Matchers::WithinAbs;

namespace {

constexpr unsigned int seedCount = 12;

// Places spread evenly over the whole Earth.
std::vector<Vec3> everywhere(int count = 3000)
{
    std::vector<Vec3> places;
    for (int i = 0; i < count; ++i) {
        const float y = 1.0f - 2.0f * (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
        const float level = std::sqrt(1.0f - y * y);
        const float turn = 2.39996323f * static_cast<float>(i);
        places.push_back({level * std::cos(turn), y, level * std::sin(turn)});
    }
    return places;
}

float brightness(Rgb colour)
{
    return colour.red + colour.green + colour.blue;
}

} // namespace

TEST_CASE("the same seed gives the same Earth, another seed another one")
{
    const EarthSurface once(5);
    const EarthSurface again(5);
    const EarthSurface other(6);
    int different = 0;
    for (const Vec3& place : everywhere(300)) {
        REQUIRE(once.at(place).colour.red == again.at(place).colour.red);
        REQUIRE(once.at(place).cloud == again.at(place).cloud);
        different += once.at(place).land != other.at(place).land ? 1 : 0;
    }
    REQUIRE(different > 0);
}

TEST_CASE("most of the Earth is sea, and there is always land")
{
    float all = 0.0f;
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const EarthSurface earth(seed);
        int land = 0;
        const std::vector<Vec3> places = everywhere();
        for (const Vec3& place : places) {
            land += earth.at(place).land ? 1 : 0;
        }
        const float share = static_cast<float>(land) / static_cast<float>(places.size());
        REQUIRE(share > 0.10f);
        REQUIRE(share < 0.60f);
        all += share;
    }
    REQUIRE_THAT(all / static_cast<float>(seedCount), WithinAbs(0.33, 0.08));
}

TEST_CASE("the poles are under ice, the warm half of the Earth has none")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const EarthSurface earth(seed);
        REQUIRE(earth.at({0.0f, 1.0f, 0.0f}).ice > 0.5f);
        REQUIRE(earth.at({0.0f, -1.0f, 0.0f}).ice > 0.5f);
        for (const Vec3& place : everywhere(1000)) {
            if (std::abs(place.y) < 0.5f) {
                REQUIRE(earth.at(place).ice == 0.0f);
            }
        }
    }
}

TEST_CASE("the land is greener at the equator and sandier round the tropics")
{
    // Red against green: sand has more red, forests more green.
    float equator = 0.0f;
    float tropics = 0.0f;
    int equatorPlaces = 0;
    int tropicsPlaces = 0;
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const EarthSurface earth(seed);
        for (const Vec3& direction : everywhere()) {
            const EarthPlace place = earth.at(direction);
            if (!place.land || place.cloud > 0.05f) {
                continue;
            }
            const float north = std::abs(direction.y);
            const float sand = place.colour.red / place.colour.green;
            if (north < 0.08f) {
                equator += sand;
                ++equatorPlaces;
            } else if (north > 0.35f && north < 0.45f) {
                tropics += sand;
                ++tropicsPlaces;
            }
        }
    }
    REQUIRE(equatorPlaces > 0);
    REQUIRE(tropicsPlaces > 0);
    REQUIRE(tropics / static_cast<float>(tropicsPlaces)
        > 1.3f * equator / static_cast<float>(equatorPlaces));
}

TEST_CASE("clouds cover part of the sky, never all of it nor none")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const EarthSurface earth(seed);
        float cover = 0.0f;
        const std::vector<Vec3> places = everywhere();
        for (const Vec3& place : places) {
            const float cloud = earth.at(place).cloud;
            REQUIRE(cloud >= 0.0f);
            REQUIRE(cloud <= 1.0f);
            cover += cloud;
        }
        cover /= static_cast<float>(places.size());
        REQUIRE(cover > 0.10f);
        REQUIRE(cover < 0.60f);
    }
}

TEST_CASE("cities are lit only on land, and there are some on every Earth")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const EarthSurface earth(seed);
        int lit = 0;
        for (const Vec3& direction : everywhere()) {
            const EarthPlace place = earth.at(direction);
            if (brightness(place.nightLights) > 0.0f) {
                REQUIRE(place.land);
            }
            lit += brightness(place.nightLights) > 0.3f ? 1 : 0;
        }
        REQUIRE(lit > 0);
    }
}

TEST_CASE("the picture of the Earth joins up with itself, with north at the top")
{
    const EarthSurface earth(3);
    for (float down : {0.1f, 0.3f, 0.5f, 0.7f, 0.9f}) {
        REQUIRE(length(earthDirection(0.0f, down) - earthDirection(1.0f, down)) < 1e-5f);
        const Rgb left = earth.at(earthDirection(0.0f, down)).colour;
        const Rgb right = earth.at(earthDirection(1.0f, down)).colour;
        REQUIRE_THAT(left.red - right.red, WithinAbs(0.0, 0.01));
        REQUIRE_THAT(length(earthDirection(0.37f, down)), WithinAbs(1.0, 1e-5));
    }
    REQUIRE(earthDirection(0.4f, 0.0f).y > 0.999f);
    REQUIRE(earthDirection(0.4f, 1.0f).y < -0.999f);
}

TEST_CASE("day dies away gradually into a warm dusk and then night")
{
    float before = brightness(earthDaylight(1.0f));
    REQUIRE(before > 3.0f);
    for (float facing = 1.0f; facing >= -1.0f; facing -= 0.01f) {
        const float now = brightness(earthDaylight(facing));
        REQUIRE(now <= before + 0.01f);
        REQUIRE(before - now < 0.25f);
        before = now;
    }
    REQUIRE(brightness(earthDaylight(-1.0f)) < 0.1f);

    const Rgb dusk = earthDaylight(0.0f);
    REQUIRE(dusk.red > dusk.green);
    REQUIRE(dusk.red > dusk.blue);
}

TEST_CASE("the cities' lights show by night and never by day")
{
    REQUIRE(earthNight(1.0f) == 0.0f);
    REQUIRE(earthNight(0.1f) == 0.0f);
    REQUIRE(earthNight(-0.5f) == 1.0f);
    REQUIRE(earthNight(-1.0f) == 1.0f);
}
