#include "menu_view.h"

#include "raylib.h"

#include <algorithm>
#include <string>

namespace {

// Sizes for a window 720 high; drawn through UiScale (ADR-9).
constexpr int headingFontSize = 72;
constexpr int gapBelowHeading = 24;
constexpr int entryFontSize = 32;
constexpr int entryLineHeight = 44;
constexpr int boxPadding = 20;
const char* const selectedMarker = "> ";

std::string shownText(const Menu& menu, std::size_t index)
{
    const std::string& entry = menu.entries()[index];
    return index == menu.selectedIndex() ? selectedMarker + entry : entry;
}

} // namespace

void drawMenu(const Menu& menu, int centreX, int top, const UiScale& scale)
{
    const std::size_t count = menu.entries().size();
    const int fontSize = scale.px(entryFontSize);
    const int lineHeight = scale.px(entryLineHeight);
    const int padding = scale.px(boxPadding);

    // The box is as wide as the widest entry, arrow included, so it does not
    // change size while the selection moves.
    int widest = 0;
    for (const std::string& entry : menu.entries()) {
        const std::string withMarker = selectedMarker + entry;
        widest = std::max(widest, MeasureText(withMarker.c_str(), fontSize));
    }
    const int width = widest + 2 * padding;
    const int height = static_cast<int>(count) * lineHeight + 2 * padding;
    DrawRectangle(centreX - width / 2, top, width, height, Fade(BLACK, 0.6f));

    for (std::size_t i = 0; i < count; ++i) {
        const std::string text = shownText(menu, i);
        const int textWidth = MeasureText(text.c_str(), fontSize);
        const int y = top + padding + static_cast<int>(i) * lineHeight;
        const Color colour = i == menu.selectedIndex() ? YELLOW : WHITE;
        DrawText(text.c_str(), centreX - textWidth / 2, y, fontSize, colour);
    }
}

void drawMenuWithHeading(const char* heading, const Menu& menu, const UiScale& scale)
{
    const int fontSize = scale.px(headingFontSize);
    const int centreX = GetScreenWidth() / 2;
    const int headingY = GetScreenHeight() / 2 - fontSize - scale.px(gapBelowHeading);
    const int headingWidth = MeasureText(heading, fontSize);
    DrawText(heading, centreX - headingWidth / 2, headingY, fontSize, YELLOW);

    drawMenu(menu, centreX, GetScreenHeight() / 2, scale);
}
