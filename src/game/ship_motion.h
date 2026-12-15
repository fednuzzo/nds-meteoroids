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

    // `wanted` is where the keys push, of length up to 1 (FreeCamera's
    // moveDirection); the velocity follows it for `seconds` of real time.
    void update(Vec3 wanted, float seconds);

    // Takes away the part of the velocity going along `outward` (of length
    // 1), if it goes that way: against the boundary, the ship stops pushing
    // and slides along it.
    void stopGoingAlong(Vec3 outward);

    // Stopped.
    void reset();

    Vec3 velocity() const;

private:
    Vec3 velocity_{};
};
