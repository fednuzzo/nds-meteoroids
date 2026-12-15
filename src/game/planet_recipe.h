#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <vector>

// The kinds of planet, and the recipe for each: how the uneven sphere (the
// land) is shaped and coloured, what colour the smooth sphere (the sea) is,
// and the extras of each kind: craters, bands, cracks, polar caps. A kind
// is data, not code of its own: src/game/planet builds any planet from its
// recipe. Plain C++: no raylib here, so it can be tested without a window.

enum class PlanetKind {
    Earth, // blue seas, green and brown lands, white peaks and polar caps
    Rocky, // no sea: grey-brown rock full of craters
    Gas,   // no land: a smooth ball in bands of cream, ochre and rust
    Ice,   // a dark frozen sea, white and pale blue lands, darker cracks
};

// A colour at a height, given as a share of the land's relief: 0 is the
// sea's level, 1 the highest the land can rise, -1 the lowest.
struct ColourStop {
    float height;
    Rgb colour;
};

// A crater: where it is on the sphere and how wide it is, as an angle seen
// from the planet's centre, in radians.
struct Crater {
    Vec3 direction;
    float size;
};

// The Earth's land rises and sinks by at most this share of its radius.
constexpr float earthRelief = 0.06f;

struct PlanetRecipe {
    PlanetKind kind = PlanetKind::Earth;

    // The uneven sphere.
    bool hasLand = true;
    float frequency = 1.6f; // how many features across the planet
    int octaves = 5;        // layers of finer detail
    float relief = earthRelief;
    float seaBias = 0.08f;  // pushes the land down: more sea than land
    std::vector<ColourStop> landColours;

    // The smooth sphere.
    bool hasSea = true;
    Rgb deepSea;    // where the land beneath is deep
    Rgb shallowSea; // where it comes close to the surface

    // Extras.
    bool polarCaps = false;
    Rgb capColour;
    int craterCount = 0;
    float smallestCrater = 0.0f;
    float largestCrater = 0.0f;
    float craterDepth = 0.0f;  // in the same measure as the land's noise
    std::vector<Rgb> bands;    // colours of the bands, from pole to pole
    float bandCount = 0.0f;    // how many bands from pole to pole
    float bandWarp = 0.0f;     // how much the noise bends them
    float crackWidth = 0.0f;   // 0: no cracks
    Rgb crackColour;
};

PlanetRecipe recipeFor(PlanetKind kind);

// The craters of a planet made from `recipe` with `seed`: always the same
// ones for the same seed.
std::vector<Crater> cratersOf(const PlanetRecipe& recipe, unsigned int seed);

// How much the craters lower or raise the land at `direction` (of length
// 1), in the same measure as the land's noise: a bowl inside each crater,
// a raised rim round its edge, nothing far from it.
float craterShape(const std::vector<Crater>& craters, float depth, Vec3 direction);

// The colour at `height` (a share of the relief): blended between the two
// stops round it; below the first or above the last, that stop's colour.
// Two stops at the same height make a sharp edge.
Rgb colourAt(const std::vector<ColourStop>& stops, float height);
