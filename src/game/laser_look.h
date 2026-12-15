#pragma once

#include "star_tint.h"
#include "sun_light.h"

// How the lasers look: red, bright beams made by code (ADR-4). Each is a
// thin rod, a nearly white core inside a vivid red edge, wrapped in a soft
// red halo; when the ship fires, a short red flash lights at each muzzle.
// Lasers give light, they take none: they look the same on the sunny side
// and in the shade. Plain C++: no raylib here, so it can be tested without a
// window.
namespace laser_look {

// The rod: a red edge and, inside it, a core almost white.
constexpr Rgb edgeColour{1.0f, 0.12f, 0.08f};
constexpr Rgb coreColour{1.0f, 0.85f, 0.8f};
constexpr float edgeRadius = 0.07f;
constexpr float coreRadius = 0.03f;

// The halo: soft red glows along the rod, `glowSpacing` apart, each
// `glowSize` across and as bright as `glowStrength` at its heart.
constexpr StarTint glowTint{1.0f, 0.15f, 0.1f};
constexpr float glowSize = 1.1f;
constexpr float glowSpacing = 0.5f;
constexpr float glowStrength = 0.45f;

// The flash at each muzzle when the ship fires.
constexpr float flashSeconds = 0.1f;
constexpr float flashSize = 1.6f;

// How bright the muzzle flash is, `seconds` of scene time after the shot:
// full at once, then fading smoothly to nothing by `flashSeconds`, and never
// coming back.
float muzzleFlash(float seconds);

} // namespace laser_look
