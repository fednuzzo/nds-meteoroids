#include "briefing_view.h"

#include "menu_view.h"

#include "game/menu_layout.h"
#include "game/text_wrap.h"

#include "raylib.h"

#include <string>
#include <vector>

namespace {

// The height of the menu with one entry, as drawMenu draws it (src/view/menu_view).
constexpr int oneEntryMenuHeight = menu_look::entryLineHeight + 2 * menu_look::boxPadding;

} // namespace

void drawBriefing(const BriefingScreen& briefing, const UiScale& scale)
{
    namespace look = briefing_look;
    const int titleSize = scale.px(look::titleFontSize);
    const int textSize = scale.px(look::textFontSize);
    const int lineHeight = scale.px(look::textLineHeight);

    const TextWidth widthOf = [textSize](const std::string& text) {
        return MeasureText(text.c_str(), textSize);
    };
    const std::vector<std::string> lines =
        wrapWords(briefing.briefing().text, scale.px(look::textWidth), widthOf);

    // Everything together, centred from top to bottom.
    const int height = titleSize + scale.px(look::gapBelowTitle)
        + static_cast<int>(lines.size()) * lineHeight + scale.px(look::gapAboveMenu)
        + scale.px(oneEntryMenuHeight);
    int y = (GetScreenHeight() - height) / 2;
    const int centreX = GetScreenWidth() / 2;

    const char* title = briefing.briefing().title.c_str();
    DrawText(title, centreX - MeasureText(title, titleSize) / 2, y, titleSize, YELLOW);
    y += titleSize + scale.px(look::gapBelowTitle);

    for (const std::string& line : lines) {
        DrawText(line.c_str(), centreX - MeasureText(line.c_str(), textSize) / 2, y, textSize, WHITE);
        y += lineHeight;
    }
    y += scale.px(look::gapAboveMenu);

    drawMenu(briefing.menu(), centreX, y, scale);
}
