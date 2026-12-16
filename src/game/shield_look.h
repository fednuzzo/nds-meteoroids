#pragma once

#include "shield.h"
#include "sun_light.h"
#include "vec3.h"

// How the shield looks (Federico's choice): a see-through bubble round the
// ship, barely there while charged; at a knock it flares up in pale blue,
// brightest where it was struck, and fades in shield::flashSeconds; while
// it charges again it is not there at all. Its light adds to what is
// behind it. The player's eye sits inside the bubble, so it is seen from
// within: the flare is a blue veil over the view, stronger on the side of
// the knock.
// Plain C++: no raylib here, so it can be tested without a window.

namespace shield_look {
constexpr Rgb colour{0.35f, 0.75f, 1.0f};
constexpr float restingOpacity = 0.03f; // charged: barely there
constexpr float flashOpacity = 0.6f;    // at the point of the knock, at once
// Away from the knock, the flare is this share of its strongest.
constexpr float flashFloor = 0.2f;
// How tightly the flare gathers round the point of the knock.
constexpr float flashFocus = 4.0f;
constexpr int splits = 3; // the bubble's sphere of triangles
} // namespace shield_look

// How strongly the bubble shows at the point of its surface in direction
// `towards` from its centre (of length 1): from 0, not there, up.
float shieldOpacityAt(const Shield& shield, Vec3 towards);
