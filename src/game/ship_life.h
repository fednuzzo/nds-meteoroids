#pragma once

#include "vec3.h"

// Whether the player's ship is there (Federico's decision): with its
// shield not charged, a meteoroid that touches its hull destroys it. It
// vanishes in a flash, and some two seconds later it comes back at the
// centre of the sphere, with its shield charged, but only once no
// meteoroid is near the centre (as in the classic). Everything follows the
// scene's time. In the game proper this will cost a life.
// Plain C++: no raylib here, so it can be tested without a window.

namespace ship_life {
constexpr float hullRadius = 1.3f;   // the hull as a ball, smaller than the shield
constexpr float returnSeconds = 2.0f; // the least wait before it comes back
constexpr float clearRadius = 15.0f;  // round the centre, free of meteoroids
constexpr float flashSeconds = 0.5f;  // how long the flash of its end lasts
} // namespace ship_life

class ShipLife {
public:
    bool alive() const;

    // The ship is destroyed at `where`.
    void destroy(Vec3 where);

    // Moves time on by `seconds` of the scene's time. Says whether the
    // ship came back just now: only once it has waited returnSeconds and
    // `centreIsClear` says no meteoroid is near the centre.
    bool update(float seconds, bool centreIsClear);

    // How many times it has been destroyed.
    int destroyed() const;
    // Where it was last destroyed, and how long ago, for the flash.
    Vec3 wreckAt() const;
    float secondsSinceDestroyed() const;

    // There, never destroyed.
    void reset();

private:
    static constexpr float longAgo = 1000.0f;

    bool alive_ = true;
    int destroyed_ = 0;
    Vec3 wreckAt_{};
    float secondsSinceDestroyed_ = longAgo;
};

// How bright the flash of the ship's end is `seconds` after it: 1 at once,
// fading to 0 in ship_life::flashSeconds.
float wreckFlashStrength(float seconds);
