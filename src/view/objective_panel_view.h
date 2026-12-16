#pragma once

#include "game/objective_panel.h"
#include "game/ui_scale.h"

// Draws the objectives' panel on the left of the screen, its top edge at
// `top` pixels (src/game/objective_panel): a dark, see-through box with the
// name in yellow, the description in white broken to fit, the counter, and
// "Completato" in green once the objective is reached.
void drawObjectivePanel(const Objective& objective, int top, const UiScale& scale);
