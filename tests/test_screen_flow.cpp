#include <catch2/catch_test_macros.hpp>

#include "game/screen_flow.h"

namespace {

ScreenInput debugChosen()
{
    ScreenInput input;
    input.debugChosen = true;
    return input;
}

ScreenInput backToTitleChosen()
{
    ScreenInput input;
    input.backToTitleChosen = true;
    return input;
}

const ScreenInput nothingPressed{};

} // namespace

TEST_CASE("the game starts on the title screen")
{
    REQUIRE(firstScreen == Screen::Title);
}

TEST_CASE("choosing Debug on the title screen opens the choice of the map, then the debug scene")
{
    REQUIRE(nextScreen(Screen::Title, debugChosen()) == Screen::ChooseMap);
    REQUIRE(nextScreen(Screen::ChooseMap, nothingPressed) == Screen::ChooseMap);
    ScreenInput chosen;
    chosen.mapChosen = true;
    REQUIRE(nextScreen(Screen::ChooseMap, chosen) == Screen::Debug);
}

TEST_CASE("Esc on the choice of the map goes back to the title")
{
    ScreenInput back;
    back.mapBack = true;
    REQUIRE(nextScreen(Screen::ChooseMap, back) == Screen::Title);
}

TEST_CASE("the title screen stays until Debug is chosen")
{
    REQUIRE(nextScreen(Screen::Title, nothingPressed) == Screen::Title);
    REQUIRE(nextScreen(Screen::Title, backToTitleChosen()) == Screen::Title);
}

TEST_CASE("choosing Torna al titolo in the debug scene goes back to the title")
{
    REQUIRE(nextScreen(Screen::Debug, backToTitleChosen()) == Screen::Title);
}

TEST_CASE("the debug scene stays until Torna al titolo is chosen")
{
    REQUIRE(nextScreen(Screen::Debug, nothingPressed) == Screen::Debug);
    REQUIRE(nextScreen(Screen::Debug, debugChosen()) == Screen::Debug);
}

namespace {

ScreenInput with(bool ScreenInput::*key)
{
    ScreenInput input;
    input.*key = true;
    return input;
}

} // namespace

TEST_CASE("Nuova campagna goes to the choice of the level, then to the briefing")
{
    REQUIRE(nextScreen(Screen::Title, with(&ScreenInput::newCampaignChosen)) == Screen::ChooseDifficulty);
    REQUIRE(nextScreen(Screen::ChooseDifficulty, nothingPressed) == Screen::ChooseDifficulty);
    REQUIRE(nextScreen(Screen::ChooseDifficulty, with(&ScreenInput::difficultyChosen)) == Screen::Briefing);
}

TEST_CASE("Esc on the choice of the level goes back to the title")
{
    REQUIRE(nextScreen(Screen::ChooseDifficulty, with(&ScreenInput::difficultyBack)) == Screen::Title);
}

TEST_CASE("the briefing has no way back: it stays until the mission starts")
{
    REQUIRE(nextScreen(Screen::Briefing, nothingPressed) == Screen::Briefing);
    REQUIRE(nextScreen(Screen::Briefing, with(&ScreenInput::difficultyBack)) == Screen::Briefing);
    REQUIRE(nextScreen(Screen::Briefing, backToTitleChosen()) == Screen::Briefing);
    REQUIRE(nextScreen(Screen::Briefing, with(&ScreenInput::missionStarted)) == Screen::Mission);
}

TEST_CASE("a mission stays until Torna al titolo, which goes back to the title")
{
    REQUIRE(nextScreen(Screen::Mission, nothingPressed) == Screen::Mission);
    REQUIRE(nextScreen(Screen::Mission, debugChosen()) == Screen::Mission);
    REQUIRE(nextScreen(Screen::Mission, backToTitleChosen()) == Screen::Title);
}

TEST_CASE("a finished mission goes to the debriefing, and Torna al titolo to the title")
{
    REQUIRE(nextScreen(Screen::Mission, with(&ScreenInput::missionCompleted)) == Screen::Debriefing);
    REQUIRE(nextScreen(Screen::Debriefing, nothingPressed) == Screen::Debriefing);
    REQUIRE(nextScreen(Screen::Debriefing, with(&ScreenInput::difficultyBack)) == Screen::Debriefing);
    REQUIRE(nextScreen(Screen::Debriefing, backToTitleChosen()) == Screen::Title);
}
