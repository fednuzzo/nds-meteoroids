#include "ship_motion.h"

#include <cmath>

void ShipMotion::update(Vec3 wanted, float seconds)
{
    if (seconds <= 0.0f) {
        return;
    }
    const bool pushing = length(wanted) > 0.0f;
    const float follow = pushing ? speedUpSeconds : slowDownSeconds;

    // Each frame it covers part of the way to the wanted velocity: the same
    // share for the same time, so the motion is smooth whatever the frame.
    const float share = 1.0f - std::exp(-seconds / follow);
    velocity_ = velocity_ + (wanted * topSpeed - velocity_) * share;
    knock_ = knock_ * std::exp(-seconds / knockSeconds);
}

void ShipMotion::knock(Vec3 velocity)
{
    knock_ = velocity;
}

void ShipMotion::stopGoingAlong(Vec3 outward)
{
    const float going = dot(velocity_, outward);
    if (going > 0.0f) {
        velocity_ = velocity_ - outward * going;
    }
    const float thrown = dot(knock_, outward);
    if (thrown > 0.0f) {
        knock_ = knock_ - outward * thrown;
    }
}

void ShipMotion::reset()
{
    velocity_ = Vec3{};
    knock_ = Vec3{};
}

Vec3 ShipMotion::velocity() const
{
    return velocity_ + knock_;
}
