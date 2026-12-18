#pragma once

#include "meteoroid.h"
#include "sun_light.h"
#include "vec3.h"
#include "world_fall.h"

#include <vector>

// The harm done to the hard meteoroids, huge and colossal (Federico's
// decision, NDS-METEOR-115): they take several hits before they break, and
// each one must show. The rock lights up where it was hit, and red-hot
// cracks open round there, longer and hotter the nearer it is to breaking.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/meteoroid_view.

namespace meteoroid_damage {
// How long the rock stays lit where it was hit.
constexpr float flashSeconds = 0.6f;
// How far from the place hit the cracks reach, as a share of the radius: at
// the first hit, and how much more when it is about to break.
constexpr float firstReach = 0.35f;
constexpr float moreReach = 1.35f;
// When it breaks: a burst of fire and glowing splinters.
constexpr float burstSeconds = 1.6f;
constexpr int splinters = 40;
} // namespace meteoroid_damage

// How many hits it takes to break a meteoroid of `size`: one, but for the
// hard ones.
int hitsToBreak(MeteoroidSize size);

// How near to breaking it is: from 0, whole, towards 1.
float damageOf(const Meteoroid& meteoroid);

// Takes a hit of the pair of lasers number `shot`, at `where` in the scene.
// The second laser of a pair that has hit it already counts for nothing.
// Says whether it counted.
bool takeHit(Meteoroid& meteoroid, int shot, Vec3 where);

// Where a laser that swept from `from` along `direction` struck it.
Vec3 strikePoint(const Meteoroid& meteoroid, Vec3 from, Vec3 direction);

// The net of cracks a rock has in it, not open yet: for each of its points,
// from 0, sound rock, to 1, the middle of a crack.
std::vector<float> cracksOf(const MeteoroidShape& shape, unsigned int seed);

// The light each point of its rock gives off now: none if it was never hit.
std::vector<Rgb> damageGlow(const MeteoroidShape& shape, const std::vector<float>& cracks,
    const Meteoroid& meteoroid);

// A hard one of that `radius` that broke, `seconds` ago.
struct MeteoroidBurst {
    Vec3 at;
    float radius = 10.0f;
    unsigned int seed = 0;
    float seconds = 0.0f;
};
std::vector<FirePuff> burstFire(const MeteoroidBurst& burst);
