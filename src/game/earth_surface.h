#pragma once

#include "noise.h"
#include "sun_light.h"
#include "vec3.h"

#include <vector>

// The Earth as it looks from space (NDS-METEOR-113): deep blue seas,
// continents each with its climates, polar ice, veils and whirls of cloud
// and, by night, the lights of the cities. Worked out a point at a time, for
// a picture laid on a smooth ball: far more detail than colours on points
// could give, as the other planets have.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/earth_view.

namespace earth_surface {
// The picture, in points: round the equator, and from pole to pole.
constexpr int pictureWidth = 1536;
constexpr int pictureHeight = 768;
// How high the ground must be, in the measure of its noise, to be land:
// about two thirds of the Earth is sea.
constexpr float seaLevel = 0.07f;
constexpr int cyclones = 9;
} // namespace earth_surface

// One place of the Earth, in full light.
struct EarthPlace {
    Rgb colour;          // the ground or the sea, with the clouds over it
    Rgb nightLights;     // its own light, seen only where it is night
    bool land = false;
    float ice = 0.0f;    // 0 to 1
    float cloud = 0.0f;  // 0, a clear sky, to 1
};

class EarthSurface {
public:
    // The same seed always gives the same Earth.
    explicit EarthSurface(unsigned int seed);

    // The place in `direction` from its centre, of length 1; north is +Y.
    EarthPlace at(Vec3 direction) const;

private:
    // A storm the clouds turn round.
    struct Cyclone {
        Vec3 middle;
        float size;  // as an angle seen from the centre, in radians
        float twist; // how far it winds the clouds, in radians
    };

    float heightAt(Vec3 direction) const;
    float cloudAt(Vec3 direction) const;

    Noise ground_;
    Noise climate_;
    Noise clouds_;
    std::vector<Cyclone> cyclones_;
};

// The place on the Earth of a point of its picture: `across` from 0 to 1
// round the equator, `down` from 0, the north pole, to 1, the south pole.
Vec3 earthDirection(float across, float down);

// The light on a place of the Earth facing the sun by `facing` (the cosine
// of the angle between its upright and the sun): full by day, dying away
// through a warm dusk, almost nothing by night.
Rgb earthDaylight(float facing);
// How much of the cities' lights shows there: none by day, all by night.
float earthNight(float facing);
