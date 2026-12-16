#pragma once

#include "game/shield.h"
#include "game/vec3.h"

// The ship's shield as a see-through bubble round `centre`, its light added
// to what is behind it, as src/game/shield_look says. It is drawn from both
// sides, since the player's eye sits inside it. Draw it inside BeginMode3D,
// after everything solid.
void drawShield(const Shield& shield, Vec3 centre);

// Lets go of the bubble's mesh; call before closing the window.
void unloadShield();
