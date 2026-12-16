#include "objective_panel_view.h"

#include "game/text_wrap.h"

#include "raylib.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

// A line as it is drawn: its text, size, colour and height.
struct DrawnLine {
    std::string text;
    int fontSize;
    int height;
    Color colour;
};

constexpr Color completedGreen{64, 230, 90, 255};

} // namespace

void drawObjectivePanel(const Objective& objective, int top, const UiScale& scale)
{
    namespace look = objective_panel;
    const int nameSize = scale.px(look::nameFontSize);
    const int textSize = scale.px(look::textFontSize);
    const int nameHeight = scale.px(look::nameLineHeight);
    const int textHeight = scale.px(look::textLineHeight);

    std::vector<DrawnLine> drawn;
    for (const ObjectiveLine& line : objectivePanelLines(objective)) {
        switch (line.kind) {
        case ObjectiveLineKind::Name:
            drawn.push_back({line.text, nameSize, nameHeight, YELLOW});
            break;
        case ObjectiveLineKind::Description: {
            const TextWidth widthOf = [textSize](const std::string& text) {
                return MeasureText(text.c_str(), textSize);
            };
            for (const std::string& piece : wrapWords(line.text, scale.px(look::wrapWidth), widthOf)) {
                drawn.push_back({piece, textSize, textHeight, WHITE});
            }
            break;
        }
        case ObjectiveLineKind::Counter:
            drawn.push_back({line.text, textSize, textHeight, WHITE});
            break;
        case ObjectiveLineKind::Completed:
            drawn.push_back({line.text, textSize, textHeight, completedGreen});
            break;
        }
    }

    const int padding = scale.px(look::padding);
    const int left = scale.px(look::left);
    int widest = 0;
    int height = 2 * padding;
    for (const DrawnLine& line : drawn) {
        widest = std::max(widest, MeasureText(line.text.c_str(), line.fontSize));
        height += line.height;
    }
    DrawRectangle(left, top, widest + 2 * padding, height, Fade(BLACK, 0.6f));

    int y = top + padding;
    for (const DrawnLine& line : drawn) {
        DrawText(line.text.c_str(), left + padding, y, line.fontSize, line.colour);
        y += line.height;
    }
}

ScreenPoint objectiveNameAt(int top, const UiScale& scale)
{
    namespace look = objective_panel;
    return {static_cast<float>(scale.px(look::left + look::padding + look::nameFontSize)),
        static_cast<float>(top + scale.px(look::padding + look::nameLineHeight / 2))};
}
