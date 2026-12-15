#pragma once

#include "game/title_screen.h"

// Draws the title screen with raylib: the stars, the title and its menu.
// With `showTitleAndMenu` false only the stars are drawn, as when the
// options are open over the title. Call it between BeginDrawing() and
// EndDrawing().
void drawTitleScreen(const TitleScreen& titleScreen, bool showTitleAndMenu = true);
