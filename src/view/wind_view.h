#pragma once

#include "game/wind.h"

#include <vector>

// Draws the wind's streaks (src/game/wind) in the 3D scene, as seen from
// `eye`: thin see-through ribbons, fading towards their tail. They go behind
// whatever is nearer, and hide nothing themselves.
void drawWind(const std::vector<WindStreak>& streaks, Vec3 eye);
