#include "debug_scene_view.h"

#include "flight_view.h"
#include "menu_view.h"
#include "mission_notice_view.h"
#include "objective_panel_view.h"

#include "game/debug_panel.h"
#include "game/ui_scale.h"

#include "raylib.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

// Interface sizes are for a window 720 high; drawn through UiScale (ADR-9).
constexpr int labelFontSize = 24;
constexpr int labelTop = 16;

constexpr int panelLeft = 10;
constexpr int panelTop = 10;
constexpr int panelPadding = 10;
constexpr int panelFontSize = 18;
constexpr int panelLineHeight = 22;

// The info panel in the top-left corner: a dark, see-through box with the
// lines of text composed by the game logic. Says where its bottom edge is.
int drawInfoPanel(const DebugScene& debugScene, const UiScale& scale)
{
    const std::vector<std::string> lines =
        debugPanelLines(debugPanelData(debugScene, GetFPS()));

    const int fontSize = scale.px(panelFontSize);
    const int lineHeight = scale.px(panelLineHeight);
    const int padding = scale.px(panelPadding);
    const int left = scale.px(panelLeft);
    const int top = scale.px(panelTop);

    int widest = 0;
    for (const std::string& line : lines) {
        widest = std::max(widest, MeasureText(line.c_str(), fontSize));
    }
    const int lineCount = static_cast<int>(lines.size());
    const int width = widest + 2 * padding;
    const int height = lineCount * lineHeight + 2 * padding;
    DrawRectangle(left, top, width, height, Fade(BLACK, 0.6f));

    for (int i = 0; i < lineCount; ++i) {
        const std::string& line = lines[static_cast<std::size_t>(i)];
        DrawText(line.c_str(), left + padding, top + padding + i * lineHeight,
            fontSize, WHITE);
    }
    return top + height;
}

} // namespace

void drawDebugScene(const DebugScene& debugScene, bool showPauseMenu)
{
    const UiScale scale(GetScreenHeight());
    const DebugToggles& toggles = debugScene.toggles();
    drawFlight(debugScene.flight(), toggles, scale);

    const int labelSize = scale.px(labelFontSize);
    const int labelX = (GetScreenWidth() - MeasureText(DebugScene::labelText, labelSize)) / 2;
    DrawText(DebugScene::labelText, labelX, scale.px(labelTop), labelSize, YELLOW);

    // The objectives' panel goes where the info panel is, or under it when
    // both show.
    int objectiveTop = scale.px(objective_panel::top);
    if (toggles.infoPanel) {
        objectiveTop = drawInfoPanel(debugScene, scale) + scale.px(objective_panel::gapBelowInfoPanel);
    }
    if (toggles.objectives && !debugScene.objective().name.empty()) {
        drawObjectivePanel(debugScene.objective(), objectiveTop, scale);
        drawMissionNotice(debugScene.flight().missionNotice(), reticleOnScreen(debugScene.flight()),
            objectiveNameAt(objectiveTop, scale), scale);
    }

    if (showPauseMenu && debugScene.pauseMenu().isOpen()) {
        drawMenuWithHeading(PauseMenu::headingText, debugScene.pauseMenu().menu(), scale);
    }
}
