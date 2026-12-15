#pragma once

#include "vec3.h"

#include <array>

// A smooth "noise": a value from -1 to 1 for every point of space, which
// changes gently from one point to the next, with no pattern that repeats
// to the eye. It is the gradient noise first described by Ken Perlin. The
// same seed always gives the same noise.
// Plain C++: no raylib here, so it can be tested without a window.
class Noise {
public:
    explicit Noise(unsigned int seed);

    // The noise at `point`: from -1 to 1. Features are about 1 unit wide.
    float at(Vec3 point) const;

    // The noise summed over `octaves` layers, each twice as fine and half as
    // strong as the one before: large shapes with smaller detail on them.
    // Still from -1 to 1.
    float fractal(Vec3 point, int octaves) const;

private:
    // A shuffled list of 0..255, written twice so that lookups never need
    // to wrap round.
    std::array<int, 512> permutation_{};
};
