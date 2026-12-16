#pragma once

#include "game/debug_toggles.h"
#include "game/flight.h"
#include "game/ui_scale.h"

// Draws the flight with raylib (src/game/flight), the same in the debug
// scene and in a mission: the sky, the planets, the meteoroids, the buoys,
// the ship and its shield, the spheres, the lasers, then over them the
// reticle with the shield's icon and the markers of the targets, and the
// score top right. `shown` says which of them are drawn; the score always
// is. Call it between BeginDrawing() and EndDrawing().
void drawFlight(const Flight& flight, const DebugToggles& shown, const UiScale& scale);

// Where the reticle is on the screen: where the guns aim.
ScreenPoint reticleOnScreen(const Flight& flight);
