#pragma once

#include "game/now_playing.h"
#include "game/ui_scale.h"

// Draws, in the bottom-right corner, a musical note made of simple shapes,
// the track's title and, smaller underneath, its author, faded by `alpha`
// (0 is invisible, 1 fully shown). Sized by `scale` (ADR-9).
// Call it between BeginDrawing() and EndDrawing(), after the screen.
void drawNowPlaying(const Track& track, float alpha, const UiScale& scale);
