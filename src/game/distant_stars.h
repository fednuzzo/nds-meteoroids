#pragma once

#include "star_tint.h"
#include "twinkle.h"
#include "vec3.h"

#include <vector>

// Far-away stars: fixed points of light all round the scene, all at the same
// distance from its centre, to help the player find their bearings.
// Plain C++: no raylib here, so it can be tested without a window.

struct DistantStar {
    Vec3 position;
    float brightness; // 0.3 (faint) to 1 (bright)
    Twinkle twinkle;  // its own rhythm of light, on the scene's clock
    StarTint tint;    // the faint colour of its light
};

// `count` stars on the sphere of `radius` round `centre`. They are spread
// evenly, with no empty patches of sky and no crowded ones, yet not on a
// visible grid: each star is nudged a little from an even layout. Each star
// twinkles with its own rhythm and has a faint colour of its own. The same
// seed always gives the same sky.
std::vector<DistantStar> makeDistantStars(Vec3 centre, float radius, int count, unsigned int seed);
