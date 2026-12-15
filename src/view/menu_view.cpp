#include "menu_view.h"

#include "raylib.h"

#include <algorithm>
#include <string>

namespace {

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

void drawMenu(const Menu& menu, int centreX, int top)
{
    const std::size_t count = menu.entries().size();

    // The box is as wide as the widest entry, arrow included, so it does not
    // change size while the selection moves.
    int widest = 0;
    for (const std::string& entry : menu.entries()) {
        const std::string withMarker = selectedMarker + entry;
        widest = std::max(widest, MeasureText(withMarker.c_str(), entryFontSize));
    }
    const int width = widest + 2 * boxPadding;
    const int height = static_cast<int>(count) * entryLineHeight + 2 * boxPadding;
    DrawRectangle(centreX - width / 2, top, width, height, Fade(BLACK, 0.6f));

    for (std::size_t i = 0; i < count; ++i) {
        const std::string text = shownText(menu, i);
        const int textWidth = MeasureText(text.c_str(), entryFontSize);
        const int y = top + boxPadding + static_cast<int>(i) * entryLineHeight;
        const Color colour = i == menu.selectedIndex() ? YELLOW : WHITE;
        DrawText(text.c_str(), centreX - textWidth / 2, y, entryFontSize, colour);
    }
}
