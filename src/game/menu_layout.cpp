#include "menu_layout.h"

#include <algorithm>

int menuBoxHeight(std::size_t entries, int lineHeight, const UiScale& scale)
{
    return static_cast<int>(entries) * lineHeight + 2 * scale.px(menu_look::boxPadding);
}

HeadedMenuLayout headedMenuLayout(int screenHeight, std::size_t entries, const UiScale& scale)
{
    namespace look = menu_look;
    const int headingAndGap = scale.px(look::headingFontSize) + scale.px(look::gapBelowHeading);
    const int margin = scale.px(look::screenMargin);

    HeadedMenuLayout layout;
    layout.lineHeight = scale.px(look::entryLineHeight);
    const int room = screenHeight - 2 * margin - headingAndGap - menuBoxHeight(0, 0, scale);
    if (entries > 0 && static_cast<int>(entries) * layout.lineHeight > room) {
        // Too long to fit: the lines draw closer, but never closer than the
        // text is high.
        layout.lineHeight = std::max(scale.px(look::entryFontSize), room / static_cast<int>(entries));
    }

    const int block = headingAndGap + menuBoxHeight(entries, layout.lineHeight, scale);
    layout.headingTop = std::max(0, (screenHeight - block) / 2);
    layout.menuTop = layout.headingTop + headingAndGap;
    return layout;
}
