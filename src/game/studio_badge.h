#pragma once

#include "screen_flow.h"
#include "ui_scale.h"

// The studio's badge on the title screen: its logo and, beside it, its name
// and, smaller underneath, its website. It sits in the bottom-left corner,
// like the music's note sits in the bottom-right one, but it never fades.
// Plain C++: no raylib here, so it can be tested without a window.
// How it looks is drawn in src/view/studio_badge_view.

struct StudioInfo {
    const char* name;
    const char* website;
    const char* logoFile; // next to the executable (ADR-11)
};

constexpr StudioInfo studio{
    "Nuzzo Dev Studio",
    "nuzzodevstudio.com",
    "assets/images/nds-monogram.png",
};

// The badge is shown only on the title screen, also while the options are
// open over it; never in the debug scene.
bool showsStudioBadge(Screen screen);

// A box on the screen, in pixels.
struct BadgeBox {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// Where each part of the badge goes.
struct StudioBadgeLayout {
    BadgeBox logo;        // empty when there is no logo to show
    int textLeft = 0;     // where the name and the website start
    int nameTop = 0;
    int nameSize = 0;     // font size of the name
    int websiteTop = 0;
    int websiteSize = 0;  // font size of the website
};

// The badge for a screen `screenHeight` pixels high, sized by `scale`
// (ADR-9). `logoAspect` is the logo's width divided by its height; 0 means
// there is no logo, and the text starts at the margin.
StudioBadgeLayout studioBadgeLayout(const UiScale& scale, int screenHeight, float logoAspect);
