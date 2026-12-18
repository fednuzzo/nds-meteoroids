#pragma once

#include "ship_model.h"
#include "vec3.h"

#include <vector>

// The glare of the sun (NDS-METEOR-111): looking towards it dazzles, the
// more the straighter one looks, and the less the more of it is covered.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/sun_view.

namespace sun_glare {
// Looking this near to the sun the glare is full, this far from it, none.
constexpr float fullWithinDegrees = 2.0f;
constexpr float noneBeyondDegrees = 42.0f;
// How quickly the eye is dazzled, and how quickly it recovers: about two
// thirds of the way in this time.
constexpr float dazzleSeconds = 0.10f;
constexpr float recoverSeconds = 0.30f;
} // namespace sun_glare

// Something round that can stand before the sun.
struct SunBlocker {
    Vec3 centre;
    float radius = 0.0f;
};

// How strong the glare is, from 0 to 1, for a gaze `angle` radians away
// from a sun with nothing before it.
float glareAt(float angle);

// How much of the sun's disc is seen from `eye`, from 0 to 1: what is left
// uncovered by `blockers` and by the hull of `ship` in `pose`, if any.
float sunShown(Vec3 eye, Vec3 sun, float sunRadius, const std::vector<SunBlocker>& blockers,
    const ShipModel* ship = nullptr, const ShipPose& pose = {});

// The glare as the eye feels it: it follows what it should be, quickly
// when dazzled, more slowly when it recovers.
class SunGlare {
public:
    void update(float wanted, float seconds);
    float strength() const; // 0 to 1
    void reset();

private:
    float strength_ = 0.0f;
};
