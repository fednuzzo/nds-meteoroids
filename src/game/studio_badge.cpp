#include "studio_badge.h"

#include <cmath>

namespace {

// Sizes for a window 720 high, like the music's note on the other side.
constexpr int screenMargin = 20;
constexpr int logoHeight = 48;
constexpr int gapAfterLogo = 12;
constexpr int nameFontSize = 20;
constexpr int websiteFontSize = 14;
constexpr int gapBetweenLines = 4;

} // namespace

bool showsStudioBadge(Screen screen)
{
    return screen == Screen::Title;
}

StudioBadgeLayout studioBadgeLayout(const UiScale& scale, int screenHeight, float logoAspect)
{
    StudioBadgeLayout layout;
    const int margin = scale.px(screenMargin);
    const int bottom = screenHeight - margin;

    layout.nameSize = scale.px(nameFontSize);
    layout.websiteSize = scale.px(websiteFontSize);
    const int textHeight = layout.nameSize + scale.px(gapBetweenLines) + layout.websiteSize;

    if (logoAspect <= 0.0f) {
        // No logo: the two lines sit on the bottom margin, from the left one.
        layout.textLeft = margin;
        layout.websiteTop = bottom - layout.websiteSize;
        layout.nameTop = bottom - textHeight;
        return layout;
    }

    // The logo stands on the bottom margin; the two lines beside it are
    // centred on its height.
    const int height = scale.px(logoHeight);
    layout.logo.height = height;
    layout.logo.width = static_cast<int>(std::lround(static_cast<float>(height) * logoAspect));
    layout.logo.x = margin;
    layout.logo.y = bottom - height;

    layout.textLeft = layout.logo.x + layout.logo.width + scale.px(gapAfterLogo);
    layout.nameTop = layout.logo.y + (height - textHeight) / 2;
    layout.websiteTop = layout.nameTop + textHeight - layout.websiteSize;
    return layout;
}
