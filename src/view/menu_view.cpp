#include "menu_view.h"

#include "game/menu_layout.h"

#include "raylib.h"

#include <algorithm>
#include <string>

namespace {

const char* const selectedMarker = "> ";

std::string shownText(const Menu& menu, std::size_t index)
{
    const std::string& entry = menu.entries()[index];
    return index == menu.selectedIndex() ? selectedMarker + entry : entry;
}

} // namespace

void drawMenu(const Menu& menu, int centreX, int top, const UiScale& scale)
{
    drawMenu(menu, centreX, top, scale, scale.px(menu_look::entryLineHeight));
}

void drawMenu(const Menu& menu, int centreX, int top, const UiScale& scale, int lineHeight)
{
    const std::size_t count = menu.entries().size();
    const int fontSize = scale.px(menu_look::entryFontSize);
    const int padding = scale.px(menu_look::boxPadding);

    // The box is as wide as the widest entry, arrow included, so it does not
    // change size while the selection moves.
    int widest = 0;
    for (const std::string& entry : menu.entries()) {
        const std::string withMarker = selectedMarker + entry;
        widest = std::max(widest, MeasureText(withMarker.c_str(), fontSize));
    }
    const int width = widest + 2 * padding;
    const int height = menuBoxHeight(count, lineHeight, scale);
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
    const int fontSize = scale.px(menu_look::headingFontSize);
    const int centreX = GetScreenWidth() / 2;
    const HeadedMenuLayout layout =
        headedMenuLayout(GetScreenHeight(), menu.entries().size(), scale);
    const int headingWidth = MeasureText(heading, fontSize);
    DrawText(heading, centreX - headingWidth / 2, layout.headingTop, fontSize, YELLOW);

    drawMenu(menu, centreX, layout.menuTop, scale, layout.lineHeight);
}
