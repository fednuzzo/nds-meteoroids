#include <catch2/catch_test_macros.hpp>

#include "game/victory_sound.h"

#include <string>

TEST_CASE("the victory jingle is astralsynthesizer's Victory, from the sounds folder")
{
    REQUIRE(std::string(victorySound.title) == "Victory");
    REQUIRE(std::string(victorySound.author) == "astralsynthesizer");
    REQUIRE(std::string(victorySound.file) == "assets/sounds/astralsynthesizer-victory.mp3");
    REQUIRE(victorySound.volume > 0.0f);
    REQUIRE(victorySound.volume <= 1.0f);
}

TEST_CASE("only the screen that closes a mission is a victory screen")
{
    REQUIRE(isVictoryScreen(Screen::Debriefing));
    REQUIRE_FALSE(isVictoryScreen(Screen::Title));
    REQUIRE_FALSE(isVictoryScreen(Screen::Debug));
    REQUIRE_FALSE(isVictoryScreen(Screen::ChooseDifficulty));
    REQUIRE_FALSE(isVictoryScreen(Screen::Briefing));
    REQUIRE_FALSE(isVictoryScreen(Screen::Mission));
}

TEST_CASE("the jingle starts once as the victory screen opens, and the music waits for it")
{
    VictoryJingle jingle;
    REQUIRE_FALSE(jingle.update(Screen::Mission, 0.1f));
    REQUIRE_FALSE(jingle.holdsMusic());

    REQUIRE(jingle.update(Screen::Debriefing, 0.1f));
    REQUIRE(jingle.holdsMusic());
    REQUIRE_FALSE(jingle.update(Screen::Debriefing, victory_sound::seconds - 0.2f));
    REQUIRE(jingle.holdsMusic());
    REQUIRE_FALSE(jingle.update(Screen::Debriefing, 0.3f));
    REQUIRE_FALSE(jingle.holdsMusic());
    // Staying on the screen, it does not start again.
    REQUIRE_FALSE(jingle.update(Screen::Debriefing, 5.0f));
}

TEST_CASE("leaving the victory screen brings the music back at once")
{
    VictoryJingle jingle;
    REQUIRE(jingle.update(Screen::Debriefing, 0.0f));
    REQUIRE_FALSE(jingle.update(Screen::Title, 0.1f));
    REQUIRE_FALSE(jingle.holdsMusic());
}

TEST_CASE("without a jingle to hear the music does not wait")
{
    VictoryJingle jingle;
    REQUIRE(jingle.update(Screen::Debriefing, 0.0f));
    jingle.finish();
    REQUIRE_FALSE(jingle.holdsMusic());
}

TEST_CASE("the jingle starts again when a victory screen opens again")
{
    VictoryJingle jingle;
    REQUIRE(jingle.update(Screen::Debriefing, 0.0f));
    jingle.update(Screen::Title, 0.1f);
    jingle.update(Screen::Mission, 0.1f);
    REQUIRE(jingle.update(Screen::Debriefing, 0.0f));
}
