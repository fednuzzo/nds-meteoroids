#pragma once

#include "ship_motion.h"
#include "vec3.h"

#include <vector>

// The "wind" (NDS-METEOR-104): thin streaks that stream past as the ship
// moves, the opposite way to where it goes, so that moving feels like
// moving. The stars cannot do it: they are too far away to slip by.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/wind_view.
//
// It is really a very fine dust standing still in space: the ship flies
// through it, and each mote is seen as a short streak along the ship's way.
// The motes fill a cube that repeats itself for ever in every direction, so
// there is dust wherever the ship goes and none is ever born or lost.

// The knobs of the effect, to be turned while looking for the right feel.
namespace wind {

constexpr int moteCount = 800;
constexpr unsigned int seed = 2104;
// Half the side of the cube of dust round the eye: no streak is farther.
constexpr float reach = 18.0f;
// A streak is as long as the way the ship makes in this time.
constexpr float trailSeconds = 0.16f;
// How visible a streak is at most, with the ship at top speed.
constexpr float strongest = 0.7f;
// Nearer to the eye than `nearest` nothing is drawn, so that no streak
// slashes across the whole view; from there to `nearClear` it fades in.
constexpr float nearest = 1.5f;
constexpr float nearClear = 4.0f;
// Beyond this part of `reach` a streak fades, to nothing at the cube's
// edge, so that none pops in or out.
constexpr float farFadeFrom = 0.5f;

} // namespace wind

// One streak: bright at its head, where the mote is, and fading to nothing
// at its tail, where the mote seems to come from.
struct WindStreak {
    Vec3 head;
    Vec3 tail;
    float opacity = 0.0f; // at the head, from 0 to 1
};

// The dust: `count` motes spread at random in a cube of half side `reach`
// centred on the origin. The same seed always gives the same dust.
std::vector<Vec3> makeWindMotes(int count, float reach, unsigned int seed);

// The streaks seen from `eye` as the ship moves at `velocity`: none while it
// stands still, longer and clearer the faster it goes.
std::vector<WindStreak> windStreaks(const std::vector<Vec3>& motes, Vec3 eye, Vec3 velocity);
