#pragma once

#include "game/briefing.h"
#include "game/ui_scale.h"

// Draws a mission's briefing over the stars of the title (src/game/briefing):
// its title big and yellow, its text in white broken to fit, and under them
// the menu with "Inizia missione", all centred on the screen. Call it after
// the stars, between BeginDrawing() and EndDrawing().
void drawBriefing(const BriefingScreen& briefing, const UiScale& scale);
