#include <catch2/catch_test_macros.hpp>

#include "game/star_tint.h"

#include <algorithm>
#include <random>

namespace {

bool sameTint(const StarTint& a, const StarTint& b)
{
    return a.red == b.red && a.green == b.green && a.blue == b.blue;
}

} // namespace

TEST_CASE("every star tint is only a hint of colour, close to white")
{
    for (const StarTint& tint : {whiteStar, bluishStar, yellowishStar, violetStar, reddishStar}) {
        // Its strongest channel is full, and none falls far below it.
        REQUIRE(std::max({tint.red, tint.green, tint.blue}) == 1.0f);
        REQUIRE(std::min({tint.red, tint.green, tint.blue}) >= 0.75f);
    }
}

TEST_CASE("each tint leans the way its name says")
{
    REQUIRE(bluishStar.blue > bluishStar.red);
    REQUIRE(yellowishStar.blue < yellowishStar.red);
    REQUIRE(yellowishStar.blue < yellowishStar.green);
    REQUIRE(violetStar.blue > violetStar.green);
    REQUIRE(violetStar.red > violetStar.green);
    REQUIRE(reddishStar.red > reddishStar.green);
    REQUIRE(reddishStar.red > reddishStar.blue);
}

TEST_CASE("most stars are white, then bluish and yellowish, few violet or reddish")
{
    std::mt19937 random(2026);
    int white = 0;
    int bluish = 0;
    int yellowish = 0;
    int violet = 0;
    int reddish = 0;
    const int count = 10000;
    for (int i = 0; i < count; ++i) {
        const StarTint tint = randomStarTint(random);
        white += sameTint(tint, whiteStar) ? 1 : 0;
        bluish += sameTint(tint, bluishStar) ? 1 : 0;
        yellowish += sameTint(tint, yellowishStar) ? 1 : 0;
        violet += sameTint(tint, violetStar) ? 1 : 0;
        reddish += sameTint(tint, reddishStar) ? 1 : 0;
    }

    REQUIRE(white + bluish + yellowish + violet + reddish == count);
    // About 55%, 20%, 15%, 5% and 5%, give or take.
    REQUIRE(white > 5200);
    REQUIRE(white < 5800);
    REQUIRE(bluish > 1800);
    REQUIRE(bluish < 2200);
    REQUIRE(yellowish > 1300);
    REQUIRE(yellowish < 1700);
    REQUIRE(violet > 350);
    REQUIRE(violet < 650);
    REQUIRE(reddish > 350);
    REQUIRE(reddish < 650);
}

TEST_CASE("the same seed gives the same tints")
{
    std::mt19937 first(5);
    std::mt19937 second(5);
    for (int i = 0; i < 100; ++i) {
        REQUIRE(sameTint(randomStarTint(first), randomStarTint(second)));
    }
}
