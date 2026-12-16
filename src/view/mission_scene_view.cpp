#include "mission_scene_view.h"

#include "flight_view.h"
#include "menu_view.h"
#include "mission_notice_view.h"
#include "objective_panel_view.h"

#include "game/ui_scale.h"

#include "raylib.h"

void drawMissionScene(const MissionScene& mission, bool showPauseMenu)
{
    const UiScale scale(GetScreenHeight());
    drawFlight(mission.flight(), MissionScene::shown(), scale);
    // The objectives on the left, where the debug scene keeps its panel.
    const int objectiveTop = scale.px(objective_panel::top);
    drawObjectivePanel(mission.objective(), objectiveTop, scale);
    drawMissionNotice(mission.flight().missionNotice(), reticleOnScreen(mission.flight()),
        objectiveNameAt(objectiveTop, scale), scale);

    if (showPauseMenu && mission.pauseMenu().isOpen()) {
        drawMenuWithHeading(PauseMenu::headingText, mission.pauseMenu().menu(), scale);
    }
}
