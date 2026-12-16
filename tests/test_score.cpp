#include <catch2/catch_test_macros.hpp>

#include "game/score.h"

TEST_CASE("each size of meteoroid is worth its points: 50 for a large one, up to 250 for a tiny one")
{
    REQUIRE(pointsFor(MeteoroidSize::Large) == 50);
    REQUIRE(pointsFor(MeteoroidSize::Medium) == 100);
    REQUIRE(pointsFor(MeteoroidSize::Normal) == 150);
    REQUIRE(pointsFor(MeteoroidSize::Small) == 200);
    REQUIRE(pointsFor(MeteoroidSize::Tiny) == 250);
}

TEST_CASE("out of the defence sphere a meteoroid is worth half")
{
    REQUIRE(pointsFor(MeteoroidSize::Large, true) == 50);
    REQUIRE(pointsFor(MeteoroidSize::Large, false) == 25);
    REQUIRE(pointsFor(MeteoroidSize::Normal, false) == 75);
    REQUIRE(pointsFor(MeteoroidSize::Tiny, false) == 125);
}

TEST_CASE("the score starts at zero, adds up, stops at eight nines and resets")
{
    Score score;
    REQUIRE(score.value() == 0);
    score.add(50);
    score.add(250);
    REQUIRE(score.value() == 300);

    score.add(score::highest);
    REQUIRE(score.value() == score::highest);

    score.reset();
    REQUIRE(score.value() == 0);
}

TEST_CASE("the score is shown as eight digits, zeros in front")
{
    REQUIRE(scoreText(0) == "00000000");
    REQUIRE(scoreText(350) == "00000350");
    REQUIRE(scoreText(score::highest) == "99999999");
    REQUIRE(scoreText(score::highest + 1) == "99999999");
}
