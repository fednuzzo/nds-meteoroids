#pragma once

#include "noise.h"
#include "sun_light.h"

#include <vector>

// The sun's fire (NDS-METEOR-111): the sun has no edge, only a blinding heart
// that frays into tongues of flame. They are a picture worked out here, a
// point at a time, and kept moving by a few layers of it: each is born on
// the sun, widens, turns a little and dies while the next one is born, so
// flames stream out of it for ever and never quite repeat.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/sun_view.

// The knobs of the effect. Distances are in the sun's own radii.
namespace sun_fire {
// The picture reaches this far from the middle; by there it has died out.
constexpr float reach = 3.0f;
// The heart: even out to `heartEven`, gone by `heartGone`.
constexpr float heartEven = 0.2f;
constexpr float heartGone = 1.5f;
// The flames start within the heart and are this long, from the shortest to
// the longest tongue.
constexpr float flamesFrom = 0.35f;
constexpr float shortestTongue = 0.6f;
constexpr float longestTongue = 2.3f;
// How many tongues there are round the sun, more or less.
constexpr float tongues = 3.4f;
constexpr unsigned int seed = 5778; // the sun's heat, in kelvin
// The layers: how many at once, how long each lives, and how much it grows.
constexpr int layers = 4;
constexpr float lifeSeconds = 9.0f;
constexpr float sizeAtBirth = 0.8f;
constexpr float sizeAtDeath = 1.35f;
constexpr float turnInLifeDegrees = 14.0f;
} // namespace sun_fire

class SunFire {
public:
    SunFire();

    // How hot it is at (x, y) from the sun's middle, in its radii: from 0,
    // nothing, to 1, the hottest.
    float heatAt(float x, float y) const;

private:
    Noise noise_;
};

// The light of fire that hot, from nothing through dark red, orange and
// yellow to almost white.
Rgb fireColour(float heat);

// How bright the blinding heart is this far from the middle: 1 to 0.
float heartAt(float distance);

// A layer of fire: the picture at a size, turned, flipped or not, and as
// strong as its moment of life says.
struct FireLayer {
    float size = 1.0f; // times the sun's radius
    float turnDegrees = 0.0f;
    bool flipped = false;
    float strength = 0.0f; // 0 at birth and at death
};

// The layers alive after `seconds` of the scene's time. Together they are
// always as strong.
std::vector<FireLayer> fireLayers(float seconds);
