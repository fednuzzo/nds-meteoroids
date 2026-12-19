#pragma once

#include "shield.h"
#include "sun_light.h"
#include "vec3.h"

// How the shield looks (Federico's choice): a see-through bubble round the
// ship, barely there while charged; at a knock it flares up in pale blue,
// brightest where it was struck, and fades in shield::flashSeconds; while
// it charges again it is not there at all. Its light adds to what is
// behind it. Seen from outside, as the player does (NDS-METEOR-119), it is
// thin and clear in its middle and brightens towards its rim, as a real
// bubble does.
// Plain C++: no raylib here, so it can be tested without a window.

namespace shield_look {
constexpr Rgb colour{0.35f, 0.75f, 1.0f};
constexpr float restingOpacity = 0.06f; // charged: barely there, and only at its rim
constexpr float flashOpacity = 0.85f;    // at the point of the knock, at once
// Away from the knock, the flare is this share of its strongest.
constexpr float flashFloor = 0.2f;
// How tightly the flare gathers round the point of the knock.
constexpr float flashFocus = 4.0f;
// How much of that shows where the bubble is seen face on, in its middle,
// while it rests and while it flares; at its rim, all of it.
constexpr float restingMiddle = 0.02f;
constexpr float flashMiddle = 0.35f;
constexpr float rimFocus = 3.0f; // how tightly the rest gathers at the rim
constexpr int splits = 4; // the bubble's sphere of triangles
} // namespace shield_look

// How strongly the bubble shows at the point of its surface in direction
// `towards` from its centre (of length 1): from 0, not there, up.
float shieldOpacityAt(const Shield& shield, Vec3 towards);

// The same, as seen along `sight` (of length 1, from the eye to that point):
// fainter the more the bubble is seen face on.
float shieldSeenAt(const Shield& shield, Vec3 towards, Vec3 sight);
