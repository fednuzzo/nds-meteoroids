#pragma once

#include "shield.h"
#include "sun_light.h"

#include <vector>

// The shield's icon beside the reticle (Federico's decision), part of what
// the player sees while playing, not only in the debug scene: a small
// heater shield drawn by code, green while the shield is charged, and while
// it charges again going from red to yellow as its charge grows.
// Plain C++: no raylib here, so it can be tested without a window.

namespace shield_icon {
// In pixels of a window 720 high (ADR-9).
constexpr int width = 12;
constexpr int height = 14;
constexpr int gap = 8; // from the reticle's ring to the icon's left edge
constexpr float opacity = 0.85f;
constexpr Rgb charged{0.25f, 0.9f, 0.35f}; // green
constexpr Rgb spent{0.95f, 0.2f, 0.15f};   // red
constexpr Rgb nearly{1.0f, 0.85f, 0.15f};  // yellow
} // namespace shield_icon

// The warning beside the shield's icon (Federico's decision,
// NDS-METEOR-62): a yellow triangle with a black exclamation mark, shown
// while the ship is out of the defence sphere, where the shield does not
// charge.
namespace shield_warning {
// In pixels of a window 720 high (ADR-9).
constexpr int width = 16;
constexpr int height = 14;
constexpr int gap = 5; // from the shield's icon to the triangle's left corner
constexpr Rgb colour{1.0f, 0.82f, 0.1f}; // yellow
// The exclamation mark, as shares of the triangle's width and height.
constexpr float markTop = 0.32f;
constexpr float markBottom = 0.7f;
constexpr float dotAt = 0.84f;
constexpr float markThickness = 0.13f; // of the width
} // namespace shield_warning

// Whether the warning shows: only while the ship is out of the defence sphere.
bool showShieldWarning(bool insideDefence);

// A point of the icon, across from its left edge and down from its top,
// each from 0 to 1.
struct IconPoint {
    float across = 0.0f;
    float down = 0.0f;
};

// The icon's colour for `shield`: green when charged; otherwise from red,
// just spent, to yellow, nearly full.
Rgb shieldIconColour(const Shield& shield);

// The icon's outline, going round once: a flat top, straight sides, then
// two curves meeting in a point at the bottom middle. The shape is convex,
// so it can be filled as a fan from its middle.
std::vector<IconPoint> shieldIconOutline();

// The warning's triangle, point up: its top middle, then its bottom left
// and bottom right corners.
std::vector<IconPoint> shieldWarningTriangle();
