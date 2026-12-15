#pragma once

#include "game/options_screen.h"
#include "game/ui_scale.h"

// Draws the options with raylib, over whatever screen is under them: the
// heading of the level shown ("OPZIONI", "GRAFICA", "INTERFACCIA") big and
// yellow, and its menu below, like the pause menu. Sized by `scale`.
// Call it between BeginDrawing() and EndDrawing().
void drawOptionsScreen(const OptionsScreen& options, const UiScale& scale);
