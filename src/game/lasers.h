#pragma once

#include "bounds_sphere.h"
#include "ship_model.h"
#include "vec3.h"

#include <vector>

// The ship's lasers. A shot is a pair of them, one from the muzzle of each
// gun, flying straight to the point the reticle marks. The ship fires three
// shots a second at most, wherever it is, and several pairs can fly
// together. Each laser flies the same way, four times the radius of the boundary
// sphere, beyond its edge if need be, then vanishes.
// Plain C++: no raylib here, so it can be tested without a window.

namespace laser_shot {
constexpr float speed = 100.0f; // units per second of scene time
constexpr float length = 4.0f; // from its tail to its head
// Three shots a second, counted in the scene's time like the flight.
constexpr float shotsPerSecond = 3.0f;
constexpr float secondsBetweenShots = 1.0f / shotsPerSecond;
// How far a laser flies before it vanishes, as times the radius of the
// boundary sphere: 200 units in the debug scene, two seconds.
constexpr float rangeInRadii = 4.0f;
} // namespace laser_shot

struct Laser {
    Vec3 head;      // its front end
    Vec3 direction; // where it flies, of length 1
    float flown = 0.0f; // how far it has flown since it was fired
    int shot = 0;       // which pair it belongs to, counting from 1
    // Where its front end was before the last move: from its tail then to
    // its head now is all it swept through, for hitting meteoroids.
    Vec3 previousHead;

    Vec3 tail() const { return head - direction * laser_shot::length; }
    Vec3 sweptFrom() const { return previousHead - direction * laser_shot::length; }
};

class Lasers {
public:
    // Only once a third of a second of the scene's time has passed since the
    // last shot (or before any).
    bool canFire() const;

    // Fires a pair from the guns of the ship in `pose`, each towards `aim`,
    // with its tail at the muzzle. Says whether it fired: too soon after the
    // last shot it does nothing.
    bool fire(const ShipModel& model, const ShipPose& pose, Vec3 aim);

    // Moves the lasers on for `seconds` of the scene's time, and takes away
    // those that have flown their whole range, four times the sphere's radius.
    void update(float seconds, const BoundsSphere& bounds);

    // Takes away the lasers at these places of inFlight(), such as those
    // that have hit a meteoroid; the others keep their order.
    void removeAt(std::vector<std::size_t> indices);

    // None flying any more.
    void clear();

    const std::vector<Laser>& inFlight() const;

    // How much of the scene's time has passed since the last shot, for the
    // muzzle flash. Long ago before any shot and after `clear`.
    float secondsSinceShot() const;

private:
    static constexpr float longAgo = 1000.0f;

    std::vector<Laser> inFlight_;
    int shots_ = 0; // never starts over, so no two pairs share a number
    float secondsSinceShot_ = longAgo;
};
