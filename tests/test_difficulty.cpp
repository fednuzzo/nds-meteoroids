#include <catch2/catch_test_macros.hpp>

#include "game/difficulty.h"

#include <string>

TEST_CASE("each level of difficulty breaks a meteoroid one more time than the one before")
{
    REQUIRE(splitsOf(Difficulty::Easy) == 1);
    REQUIRE(splitsOf(Difficulty::Normal) == 2);
    REQUIRE(splitsOf(Difficulty::Hard) == 3);
    REQUIRE(splitsOf(Difficulty::Extreme) == 4);
}

TEST_CASE("the levels have their Italian names")
{
    REQUIRE(std::string(labelOf(Difficulty::Easy)) == "Facile");
    REQUIRE(std::string(labelOf(Difficulty::Normal)) == "Normale");
    REQUIRE(std::string(labelOf(Difficulty::Hard)) == "Difficile");
    REQUIRE(std::string(labelOf(Difficulty::Extreme)) == "Estrema");
}

TEST_CASE("the next level after Estrema is Facile again")
{
    REQUIRE(next(Difficulty::Easy) == Difficulty::Normal);
    REQUIRE(next(Difficulty::Normal) == Difficulty::Hard);
    REQUIRE(next(Difficulty::Hard) == Difficulty::Extreme);
    REQUIRE(next(Difficulty::Extreme) == Difficulty::Easy);
}

TEST_CASE("each level is written in the settings by name, and read back")
{
    for (Difficulty level : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard,
             Difficulty::Extreme}) {
        REQUIRE(difficultyFromSettingName(settingNameOf(level)) == level);
    }
    REQUIRE(std::string(settingNameOf(Difficulty::Extreme)) == "estrema");
    REQUIRE_FALSE(difficultyFromSettingName("impossibile").has_value());
}

TEST_CASE("the shield charges again in 5, 10, 15 or 30 seconds, from Facile to Estrema")
{
    REQUIRE(shieldRechargeSecondsOf(Difficulty::Easy) == 5.0f);
    REQUIRE(shieldRechargeSecondsOf(Difficulty::Normal) == 10.0f);
    REQUIRE(shieldRechargeSecondsOf(Difficulty::Hard) == 15.0f);
    REQUIRE(shieldRechargeSecondsOf(Difficulty::Extreme) == 30.0f);
}

TEST_CASE("the meteoroids come more often and more of them at a time, from Facile to Estrema")
{
    REQUIRE(meteoroidSpawnSecondsOf(Difficulty::Easy) == 5.0f);
    REQUIRE(meteoroidSpawnSecondsOf(Difficulty::Normal) == 4.0f);
    REQUIRE(meteoroidSpawnSecondsOf(Difficulty::Hard) == 3.0f);
    REQUIRE(meteoroidSpawnSecondsOf(Difficulty::Extreme) == 2.0f);
    REQUIRE(mostLargeMeteoroidsOf(Difficulty::Easy) == 10);
    REQUIRE(mostLargeMeteoroidsOf(Difficulty::Normal) == 18);
    REQUIRE(mostLargeMeteoroidsOf(Difficulty::Hard) == 24);
    REQUIRE(mostLargeMeteoroidsOf(Difficulty::Extreme) == 32);
}
