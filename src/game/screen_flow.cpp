#include "screen_flow.h"

Screen nextScreen(Screen current, const ScreenInput& input)
{
    switch (current) {
    case Screen::Title:
        if (input.newCampaignChosen) {
            return Screen::ChooseDifficulty;
        }
        return input.debugChosen ? Screen::Debug : Screen::Title;
    case Screen::Debug:
        return input.backToTitleChosen ? Screen::Title : Screen::Debug;
    case Screen::ChooseDifficulty:
        if (input.difficultyChosen) {
            return Screen::Briefing;
        }
        return input.difficultyBack ? Screen::Title : Screen::ChooseDifficulty;
    case Screen::Briefing:
        // No way back from the briefing: the mission starts.
        return input.missionStarted ? Screen::Mission : Screen::Briefing;
    case Screen::Mission:
        if (input.missionCompleted) {
            return Screen::Debriefing;
        }
        return input.backToTitleChosen ? Screen::Title : Screen::Mission;
    case Screen::Debriefing:
        // Its only entry, "Torna al titolo".
        return input.backToTitleChosen ? Screen::Title : Screen::Debriefing;
    }
    return current;
}
