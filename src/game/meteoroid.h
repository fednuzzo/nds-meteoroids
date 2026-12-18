#pragma once

#include "planet.h"
#include "sun_light.h"
#include "vec3.h"
#include "world_fall.h"

#include <optional>

// The meteoroids, which give the game its name: lumps of rock made the way
// the planets are (a sphere of triangles pushed in and out by noise), but
// rougher, with a few craters and a little squashed, so that no two are
// alike: each grows from a seed of its own. They come in five sizes, and
// turn slowly on themselves.
// Plain C++: no raylib here, so it can be tested without a window.

enum class MeteoroidSize {
    Large,  // "grande"
    Medium, // "medio"
    Normal, // "normale"
    Small,  // "piccolo"
    Tiny,   // "minuscolo"
};
constexpr int meteoroidSizeCount = 5;

// How round a meteoroid's own measure is, in the scene's units: from 6 for a
// large one down to 1.4 for a tiny one.
float radiusOf(MeteoroidSize size);

namespace meteoroid_shape {
constexpr int splits = 3;          // 642 points, 1280 triangles: light enough for many
constexpr float relief = 0.22f;    // how far the noise pushes, as a share of the radius
constexpr float frequency = 1.4f;  // how many lumps across
constexpr int octaves = 4;         // layers of finer detail
constexpr float leastSquash = 0.7f; // the flattest a meteoroid gets along one axis
constexpr int fewestCraters = 1;
constexpr int mostCraters = 4;
constexpr float craterDepth = 0.9f; // in the same measure as the noise
} // namespace meteoroid_shape

// A meteoroid's rock, in its own frame (its centre at 0): points, normals,
// its own colours before any light, and triangles, like a planet's surface.
using MeteoroidShape = PlanetSurface;

// The rock of a meteoroid of `size` grown from `seed`: the same seed always
// gives the same rock; another seed, another rock.
MeteoroidShape makeMeteoroidShape(MeteoroidSize size, unsigned int seed);

// One meteoroid in the scene.
struct Meteoroid {
    int id = 0;               // its own number, never reused
    MeteoroidSize size = MeteoroidSize::Large;
    unsigned int seed = 0;    // its rock (makeMeteoroidShape)
    Vec3 position;
    Vec3 velocity;            // units per second of scene time
    float visibility = 1.0f;  // 0 see-through, 1 solid: they fade in and out far away
    bool entered = false;     // its centre has been inside the sphere
    bool aimed = false;       // born heading straight for the ship
    bool gotPast = false;     // it has come out of the sphere on the far side,
                              // after entering it
    bool slow = false;        // the tutorial's: it and its pieces go slowly
                              // (meteoroid_field::slowSpeed), whatever their size
    std::optional<WorldFall> fall; // falling on the world below, once past
    Vec3 spinAxis{0.0f, 1.0f, 0.0f}; // length 1
    float spinSpeed = 0.0f;   // radians per second of scene time
    float spinAngle = 0.0f;

    // Where it is and how far it has turned, for its light and its drawing.
    PlanetPose pose() const;
};

// A meteoroid at `position`, with its rock, its spin axis and its spin
// speed all drawn from `seed`.
Meteoroid makeMeteoroid(int id, MeteoroidSize size, unsigned int seed, Vec3 position);

// Turns it on itself for `seconds` of the scene's time.
void spin(Meteoroid& meteoroid, float seconds);
