#pragma once

#include "free_camera.h"
#include "vec3.h"

// How the ship moves: it speeds up and slows down smoothly ("easing"),
// rather than jumping to full speed and stopping dead. Pressing a key, its
// speed grows quickly but not at once; letting go, it glides a little
// before it stops. Turning stays immediate: only moving is eased.
// Plain C++: no raylib here, so it can be tested without a window.
class ShipMotion {
public:
    static constexpr float topSpeed = FreeCamera::moveSpeed; // units per second
    // How quickly the speed follows the keys: about two thirds of the way
    // in this time, while a key is pressed, and once all are let go.
    static constexpr float speedUpSeconds = 0.25f;
    static constexpr float slowDownSeconds = 0.45f;
    // How quickly a knock dies away, in the same way.
    static constexpr float knockSeconds = 0.5f;

    // `wanted` is where the keys push, of length up to 1 (FreeCamera's
    // moveDirection); the velocity follows it for `seconds` of real time.
    void update(Vec3 wanted, float seconds);

    // Takes away the part of the velocity going along `outward` (of length
    // 1), if it goes that way: against the boundary, the ship stops pushing
    // and slides along it.
    void stopGoingAlong(Vec3 outward);

    // Something far heavier struck the ship: it is thrown off at `velocity`,
    // on top of its own, which dies away in a moment.
    void knock(Vec3 velocity);

    // Stopped.
    void reset();

    Vec3 velocity() const;

private:
    Vec3 velocity_{}; // from the keys
    Vec3 knock_{};    // from the last knock
};
