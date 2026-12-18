#pragma once

#include "difficulty.h"
#include "meteoroid.h"
#include "vec3.h"

#include <vector>

// What happens when a laser meets a meteoroid (Federico's decision): the
// laser vanishes, and the meteoroid breaks into two of the next size down,
// as many times as the level of difficulty says; the last size of the
// level, hit, simply vanishes. At "Normale" a large one gives two medium
// ones, each medium one two normal ones, and a normal one hit is gone.
// The hard ones always break, at any level, once hit enough times
// (src/game/meteoroid_damage): a colossal one into two huge ones, a huge one
// into two large ones.
// Plain C++: no raylib here, so it can be tested without a window.

namespace meteoroid_split {
// The two pieces fly off this many degrees away from the way the meteoroid
// was going, one on each side...
constexpr float spreadDegrees = 30.0f;
// ...give or take up to this many, by chance.
constexpr float spreadJitterDegrees = 8.0f;
// They start this far from the meteoroid's centre, one on each side, as a
// share of a piece's own radius, so they are not one inside the other.
constexpr float startApartInRadii = 0.6f;
} // namespace meteoroid_split

// How far `point` is from the nearest point of the straight stretch
// between `from` and `to`.
float distanceToSegment(Vec3 point, Vec3 from, Vec3 to);

// Whether a laser sweeping from `from` to `to` in one frame touches
// `meteoroid`. The whole stretch counts, not only where the laser ends up,
// so a fast laser cannot jump over a tiny meteoroid.
bool laserHits(Vec3 from, Vec3 to, const Meteoroid& meteoroid);

// Whether a meteoroid of `size`, hit, breaks apart at `difficulty`, or
// simply vanishes.
bool breaksApart(MeteoroidSize size, Difficulty difficulty);

// How many meteoroids there are to break or destroy to be rid of one of
// `size` and every piece of it at `difficulty`: for a large one 3, 7, 15 or
// 31, from Facile to Estrema.
int hitsToClear(MeteoroidSize size, Difficulty difficulty);

// The pieces of `meteoroid` when it is hit at `difficulty`: two of the next
// size down, or none at all. They start at its place, fly off on either
// side of its way at the speed of their size, each with a rock of its own
// drawn from `seed`, and they keep whether it had entered the sphere and
// got past. Their id is 0: the field gives them theirs.
std::vector<Meteoroid> splitOf(const Meteoroid& meteoroid, Difficulty difficulty, unsigned int seed);
