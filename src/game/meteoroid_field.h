#pragma once

#include "bounds_sphere.h"
#include "meteoroid.h"

#include <random>
#include <vector>

// The meteoroids in flight (Federico's decision): they are born outside the
// boundary sphere and fly straight through it, never just grazing it, and
// whatever comes out the other side has got past. They do not come back in
// from the opposite side: the player's aim is to let as few past as
// possible. Everything follows the scene's time.
// Plain C++: no raylib here, so it can be tested without a window.

namespace meteoroid_field {
constexpr float spawnSeconds = 5.0f; // a large meteoroid every 5 seconds
constexpr int mostLarge = 4;         // at most this many large ones in flight
// The stretch of a path inside the sphere (its chord) is never shorter than
// this many times the radius.
constexpr float shortestChordInRadii = 1.0f;
// How far outside the sphere, beyond its own size, a meteoroid is born.
constexpr float spawnMargin = 15.0f;
} // namespace meteoroid_field

// How fast a meteoroid of `size` flies, in units per second of scene time:
// the smaller, the faster, from 4 for a large one to 10 for a tiny one.
float speedOf(MeteoroidSize size);

class MeteoroidField {
public:
    explicit MeteoroidField(unsigned int seed = 4900);

    // Moves everything on for `seconds` of the scene's time: a new large
    // meteoroid every spawnSeconds while there is room, every meteoroid
    // along its path and turning, and those out the other side counted as
    // past and taken away.
    void update(float seconds, const BoundsSphere& bounds);

    // A large meteoroid born now, outside `bounds`, on a path through it.
    void spawn(const BoundsSphere& bounds);

    const std::vector<Meteoroid>& meteoroids() const;
    // How many have got past so far.
    int passed() const;

    // Empty, with the count back to zero; the next one is born at once.
    void clear();

private:
    std::mt19937 random_;
    std::vector<Meteoroid> meteoroids_;
    float sinceSpawn_ = meteoroid_field::spawnSeconds; // so the first comes at once
    int nextId_ = 1;
    int passed_ = 0;
};
