#pragma once

#include "defended_world.h"
#include "vec3.h"

#include <vector>

// The end of a meteoroid that got past (Federico's decisions,
// NDS-METEOR-110): it falls on the world below, faster and faster, smaller
// and smaller as it goes away, with fire behind it; it blows up on the
// ground and leaves a crater there (WorldGround::dig), red-hot for a while.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/world_fall_view.

namespace world_fall {
// How long a fall lasts, from below the corridor to the ground. The true
// one would take hours; as fast as they cross the corridor, minutes.
constexpr float fallSeconds = 11.0f;
// They come down the corridor almost side by side: so that they do not all
// fall on the same spot, each is first turned this much of the way towards
// the middle of the world, then aside at random by up to so many degrees.
constexpr float towardsMiddle = 0.35f;
constexpr float scatterDegrees = 27.0f;
// A meteoroid whose way misses the world is drawn in, to a place this far
// from the middle of the world's face, as a share of its radius.
constexpr float drawnInTo = 0.8f;

// The fire: it catches after the first moment and is full later on.
constexpr float fireFrom = 0.6f;
constexpr float fireFull = 4.0f;
constexpr int trailPuffs = 30;
constexpr float trailSeconds = 1.5f; // how far back along its way it reaches

// The crater a meteoroid leaves is this wide for its own radius. Far larger
// than the true ones, which nobody would see from up here.
constexpr float smallestCrater = 18.0f;
constexpr float craterPerRadius = 12.0f;
// Beyond a large one's radius it grows more slowly: the hard ones would
// otherwise wipe out half the world.
constexpr float largeRadius = 6.0f;
constexpr float craterPerHardRadius = 6.0f;

// The blast: a flash, a ball of fire, sparks thrown up and around that fall
// back, and the crater left glowing. After impactSeconds nothing is left.
constexpr float flashSeconds = 0.7f;
constexpr float fireballSeconds = 2.4f;
constexpr float sparkSeconds = 3.2f;
constexpr float emberSeconds = 16.0f;
constexpr float impactSeconds = emberSeconds;
constexpr int sparks = 26;
} // namespace world_fall

// The way down of one meteoroid: it starts just as it was going, then the
// ground draws it in.
struct WorldFall {
    Vec3 from;
    Vec3 velocity; // as it was when the fall began
    Vec3 ground;   // where it will hit
    float seconds = 0.0f;
};

// `seed` decides how far aside it falls.
WorldFall startFall(Vec3 from, Vec3 velocity, const WorldPlace& world, unsigned int seed);
// Where it is, and how fast it goes, `seconds` after it began.
Vec3 fallPosition(const WorldFall& fall, float seconds);
Vec3 fallVelocity(const WorldFall& fall, float seconds);

// A puff of fire, light added to what is behind it.
struct FirePuff {
    Vec3 at;
    float size = 1.0f;     // across
    float heat = 1.0f;     // its colour, as in src/game/sun_fire
    float strength = 1.0f; // how bright, from 0 to 1
};

// The fire behind a meteoroid of that `radius` as it falls, from its head
// back; `seed` makes its flicker its own. None at the very start.
std::vector<FirePuff> fireTrail(const WorldFall& fall, float radius, unsigned int seed);

// How wide a crater (its radius) a meteoroid of that radius leaves.
float craterRadiusFor(float meteoroidRadius);

// A blast on the ground, `seconds` after it happened.
struct WorldImpact {
    Vec3 at;
    Vec3 up{0.0f, 1.0f, 0.0f}; // away from the ground, of length 1
    float craterRadius = 10.0f;
    unsigned int seed = 0;
    float seconds = 0.0f;
};
std::vector<FirePuff> impactFire(const WorldImpact& impact);
