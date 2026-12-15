#pragma once

#include "game/title_screen.h"

// Draws the title screen with raylib: the stars, the title and its menu.
// Call it between BeginDrawing() and EndDrawing().
void drawTitleScreen(const TitleScreen& titleScreen);
