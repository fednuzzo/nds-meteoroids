#pragma once

#include "game/menu.h"
#include "game/ui_scale.h"

// Draws a menu with raylib: a dark, see-through box, like the info panel,
// with the entries centred on `centreX`, starting at `top`. The selected
// entry is yellow with an arrow in front; the others are white. Text and box
// are sized by `scale` (ADR-9).
// Call it between BeginDrawing() and EndDrawing().
void drawMenu(const Menu& menu, int centreX, int top, const UiScale& scale);
