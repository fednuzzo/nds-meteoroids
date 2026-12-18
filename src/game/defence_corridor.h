#pragma once

#include "vec3.h"

#include <random>
#include <vector>

// The defence area of a map with a world to protect (Federico's decisions,
// NDS-METEOR-114): a cylinder, the corridor where the star command signals
// that the meteoroids heading for the world will pass. They come in at its
// top and fall along it; whatever goes out below its foot has got past. It
// takes the place of the defence sphere of the other maps
// (src/game/bounds_sphere): inside it the shield charges and the hits score
// in full.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/corridor_view.
struct DefenceCorridor {
    Vec3 centre{};
    Vec3 flow{0.0f, -1.0f, 0.0f}; // the way they fall, of length 1
    float radius = 50.0f;
    float halfLength = 100.0f;    // from the centre to the top, and to the foot
};

namespace defence_corridor {
// The paths cross the middle of the corridor at most this far from its axis,
// as a share of the radius, so that none grazes its wall, and no farther
// than lets the largest ones fit in it...
constexpr float widestPath = 0.8f;
// ...and each leans by at most this slope, so that they look like a swarm
// and not like a marching army.
constexpr float mostLean = 0.12f;

// The lines that draw it: rings round it, evenly spaced from top to foot,
// and lines along it, all cut in short stretches.
constexpr int rings = 9;
constexpr int stretchesPerRing = 64;
constexpr int lines = 16;
constexpr int stretchesPerLine = 50;
// How solid they are, and how much more where the wave of light passes: it
// runs down the corridor and says which way the world is.
constexpr float restingOpacity = 0.20f;
constexpr float waveOpacity = 0.50f;
constexpr float waveSpeed = 45.0f;    // units per second
constexpr float waveSpacing = 100.0f; // from one wave to the next
constexpr float waveTail = 22.0f;     // how far behind its front it dies away
// How long it takes to show up, and to go.
constexpr float fadeSeconds = 1.5f;
} // namespace defence_corridor

// How far down the corridor `point` is: 0 at its middle, -halfLength at the
// top, halfLength at the foot.
float alongCorridor(const DefenceCorridor& corridor, Vec3 point);
bool insideCorridor(const DefenceCorridor& corridor, Vec3 point);
// How far `point` is from the corridor: 0 inside it.
float distanceFromCorridor(const DefenceCorridor& corridor, Vec3 point);
// Whether something of that `size` (its radius) has got past: wholly below
// the foot, wherever it came out, and still going down. What was thrown back
// up, or far off to a side, has not.
bool pastCorridor(const DefenceCorridor& corridor, Vec3 position, Vec3 velocity, float size);

// A way in from above, down the corridor from top to foot.
struct CorridorPath {
    Vec3 start;     // `before` units before the middle of the corridor
    Vec3 direction; // of length 1
};
// For something of that `size` (its radius).
CorridorPath pathDown(const DefenceCorridor& corridor, std::mt19937& random, float before,
    float size = 0.0f);

// A short stretch of the lines that draw the corridor, `opacity` solid.
struct CorridorStretch {
    Vec3 from;
    Vec3 to;
    float opacity = 0.0f;
};
// All of them, at this moment of the scene's time.
std::vector<CorridorStretch> corridorStretches(const DefenceCorridor& corridor, float sceneSeconds);

// The star command's signal: the corridor shows up when meteoroids are
// coming and goes when there are none left.
class CorridorSignal {
public:
    void update(bool coming, float seconds);
    // From 0, not there, to 1.
    float strength() const;
    void reset();

private:
    float strength_ = 0.0f;
};
