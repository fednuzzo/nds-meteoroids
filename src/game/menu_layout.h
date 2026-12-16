#pragma once

#include "ui_scale.h"

#include <cstddef>

// Where a menu with a heading ("PAUSA", "OPZIONI", "INTERFACCIA"…) is drawn
// (NDS-METEOR-92): the heading, the gap under it and the menu's box are
// centred together from top to bottom, so that a long menu still fits on the
// screen; if even so it does not, its lines draw closer, never closer than
// the text is high. Plain C++: no raylib here, so it can be tested without
// a window. src/view/menu_view draws it.

namespace menu_look {
// In pixels of a window 720 high (ADR-9).
constexpr int headingFontSize = 72;
constexpr int gapBelowHeading = 24;
constexpr int entryFontSize = 32;
constexpr int entryLineHeight = 44;
constexpr int boxPadding = 20;
// What is left free above and below a menu that only just fits.
constexpr int screenMargin = 20;
} // namespace menu_look

struct HeadedMenuLayout {
    int headingTop = 0; // where the heading's text starts
    int menuTop = 0;    // where the menu's box starts
    int lineHeight = 0; // how far apart the entries are
};

// How high the box of a menu of `entries` lines `lineHeight` apart is.
int menuBoxHeight(std::size_t entries, int lineHeight, const UiScale& scale);

// Where a menu of `entries` with a heading goes on a screen `screenHeight`
// pixels high.
HeadedMenuLayout headedMenuLayout(int screenHeight, std::size_t entries, const UiScale& scale);
