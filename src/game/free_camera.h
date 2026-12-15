#pragma once

#include "vec3.h"

// What the player asks the camera to do in one frame.
struct CameraInput {
    float forward = 0.0f; // 1 forward (W), -1 back (S)
    float right = 0.0f;   // 1 right (D), -1 left (A)
    float up = 0.0f;      // 1 up (E), -1 down (Q)
    float lookRight = 0.0f; // mouse movement to the right, in pixels
    float lookUp = 0.0f;    // mouse movement upwards, in pixels
};

// A camera that flies freely: the player in the debug scene.
// Plain C++: no raylib here, so it can be tested without a window.
//
// It remembers where it is and where it looks. Where it looks is given by two
// angles: yaw (turning left or right) and pitch (looking up or down).
class FreeCamera {
public:
    static constexpr float moveSpeed = 10.0f;          // units per second
    static constexpr float lookSensitivity = 0.003f;   // radians per pixel
    static constexpr float maxPitch = 1.5533430f;      // 89 degrees, in radians

    // Moves and turns the camera for `seconds` of time.
    void update(const CameraInput& input, float seconds);

    // Where W/S, A/D and E/Q push, as the camera looks now: of length up to
    // 1, never more, even with two keys pressed together.
    Vec3 moveDirection(const CameraInput& input) const;

    Vec3 position() const;
    // Puts the camera somewhere else, keeping where it looks.
    void setPosition(Vec3 position);
    float yaw() const;
    float pitch() const;

    // The direction the camera looks at, with length 1.
    Vec3 forward() const;
    // The direction to the camera's right, level with the ground, length 1.
    Vec3 right() const;

private:
    Vec3 position_{}; // starts at the centre of the scene
    float yaw_ = 0.0f;   // 0 looks towards -Z; positive turns right
    float pitch_ = 0.0f; // 0 looks level; positive looks up
};
