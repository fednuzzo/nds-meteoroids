#include "ship_bank.h"

#include <algorithm>
#include <cmath>

void ShipBank::update(float turn, float forward, float seconds)
{
    if (seconds <= 0.0f) {
        return;
    }
    const float wantedRoll =
        std::clamp(rollPerTurnSpeed * turn / seconds, -largestRoll, largestRoll);
    const float wantedPitch = -largestPitch * std::clamp(forward, -1.0f, 1.0f);

    // Each frame it covers part of the way to where it wants to be: the
    // same share for the same time, so it never jumps, whatever the frame.
    const float share = 1.0f - std::exp(-seconds / followSeconds);
    roll_ += (wantedRoll - roll_) * share;
    pitch_ += (wantedPitch - pitch_) * share;
}

float ShipBank::roll() const
{
    return roll_;
}

float ShipBank::pitch() const
{
    return pitch_;
}

void ShipBank::reset()
{
    roll_ = 0.0f;
    pitch_ = 0.0f;
}

ShipPose tiltedPose(const ShipPose& pose, float roll, float pitch)
{
    const Vec3 right = pose.right();

    // The tip up (or down) round the ship's right side.
    ShipPose tilted = pose;
    tilted.forward = pose.forward * std::cos(pitch) + pose.up * std::sin(pitch);
    tilted.up = pose.up * std::cos(pitch) - pose.forward * std::sin(pitch);

    // Then the right wing down (or up) round the ship's length.
    tilted.up = tilted.up * std::cos(roll) + right * std::sin(roll);
    return tilted;
}
