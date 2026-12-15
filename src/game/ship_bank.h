#pragma once

#include "ship_model.h"

// How the ship leans as it flies, to make it feel alive: turning right or
// left it banks to that side; going forward its tip dips a little, going
// back it rises. When the player stops, it settles back level. Only the
// ship leans: the eye stays upright.
// Plain C++: no raylib here, so it can be tested without a window.
class ShipBank {
public:
    // The most it leans, in radians: 20 degrees to the side, 8 forward or back.
    static constexpr float largestRoll = 20.0f * 3.14159265f / 180.0f;
    static constexpr float largestPitch = 8.0f * 3.14159265f / 180.0f;
    // How much it banks for each radian per second of turning.
    static constexpr float rollPerTurnSpeed = 0.2f;
    // How quickly it follows: about two thirds of the way in this time.
    static constexpr float followSeconds = 0.18f;

    // `turn` is how far the player turned right in this frame, in radians
    // (negative: left); `forward` is how the player moves, from -1 (back)
    // to 1 (forward); both over `seconds` of real time.
    void update(float turn, float forward, float seconds);

    // Positive when the right wing dips.
    float roll() const;
    // Positive when the tip rises.
    float pitch() const;

    // Level again.
    void reset();

private:
    float roll_ = 0.0f;
    float pitch_ = 0.0f;
};

// `pose` leant by `pitch` (its tip up round its right side) and then by
// `roll` (its right wing down round its length).
ShipPose tiltedPose(const ShipPose& pose, float roll, float pitch);
