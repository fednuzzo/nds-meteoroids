#pragma once

#include "model_kit.h"
#include "vec3.h"

#include <array>

// The NDS88 (Federico's idea, NDS-METEOR-119): the explorer's ship the
// player starts with. Still an arrowhead: the cockpit at its point, the back
// wide with its wings, notched between them. Light rather than sturdy, with
// its two engines and its two plain guns as pieces of their own.
// Plain C++: no raylib here, so it can be tested without a window.
//
// Its own frame: forward is -Z, up is +Y, right is +X, and its middle is at
// 0, so that it turns and leans round it and its shield wraps it evenly. One
// unit is 5 metres.
namespace nds88 {
constexpr float length = 2.6f;   // 13 metres, from its tip to its nozzles
constexpr float halfSpan = 1.0f; // 10 metres from wing tip to wing tip
// The right gun's muzzle, where its laser comes out; the left one mirrors it.
constexpr Vec3 gunMuzzle{0.60f, -0.055f, -0.62f};
} // namespace nds88

KitMesh makeNds88();

// Its outline in a few dozen triangles, for what only asks whether the ship
// is in the way, such as the sun's glare (src/game/sun_glare).
KitMesh makeNds88Outline();
