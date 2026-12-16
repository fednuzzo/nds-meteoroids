#pragma once

#include "game/mission_notice.h"
#include "game/objective_panel.h"
#include "game/ui_scale.h"

// Draws the objectives' panel on the left of the screen, its top edge at
// `top` pixels (src/game/objective_panel): a dark, see-through box with the
// name in yellow, the description in white broken to fit, the counter, and
// "Completato" in green once the objective is reached.
void drawObjectivePanel(const Objective& objective, int top, const UiScale& scale);

// Where the objective's name stands in the panel whose top edge is at
// `top`: the notice of a new objective flies there (src/game/mission_notice).
ScreenPoint objectiveNameAt(int top, const UiScale& scale);
