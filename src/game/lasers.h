#pragma once

#include "bounds_sphere.h"
#include "ship_model.h"
#include "vec3.h"

#include <vector>

// The ship's lasers. A shot is a pair of them, one from the muzzle of each
// gun, flying straight to the point the reticle marks. The ship fires two
// shots a second at most, wherever it is: several pairs can fly together,
// and each laser vanishes once it has left the boundary sphere.
// Plain C++: no raylib here, so it can be tested without a window.

namespace laser_shot {
constexpr float speed = 80.0f; // units per second of scene time
constexpr float length = 4.0f; // from its tail to its head
// Two shots a second, counted in the scene's time like the lasers' flight.
constexpr float shotsPerSecond = 2.0f;
constexpr float secondsBetweenShots = 1.0f / shotsPerSecond;
} // namespace laser_shot

struct Laser {
    Vec3 head;      // its front end
    Vec3 direction; // where it flies, of length 1

    Vec3 tail() const { return head - direction * laser_shot::length; }
};

class Lasers {
public:
    // Only once half a second of the scene's time has passed since the last
    // shot (or before any).
    bool canFire() const;

    // Fires a pair from the guns of the ship in `pose`, each towards `aim`,
    // with its tail at the muzzle. Says whether it fired: too soon after the
    // last shot it does nothing.
    bool fire(const ShipModel& model, const ShipPose& pose, Vec3 aim);

    // Moves the lasers on for `seconds` of the scene's time, and takes away
    // those that have left the sphere: tail and all, and going away from it.
    void update(float seconds, const BoundsSphere& bounds);

    // None flying any more.
    void clear();

    const std::vector<Laser>& inFlight() const;

    // How much of the scene's time has passed since the last shot, for the
    // muzzle flash. Long ago before any shot and after `clear`.
    float secondsSinceShot() const;

private:
    static constexpr float longAgo = 1000.0f;

    std::vector<Laser> inFlight_;
    float secondsSinceShot_ = longAgo;
};
