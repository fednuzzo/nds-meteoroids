#include "lasers.h"

#include <algorithm>

bool Lasers::canFire() const
{
    return secondsSinceShot_ >= laser_shot::secondsBetweenShots;
}

bool Lasers::fire(const ShipModel& model, const ShipPose& pose, Vec3 aim)
{
    if (!canFire()) {
        return false;
    }
    for (const ShipGun& gun : model.guns) {
        const Vec3 muzzle = pose.toScene(gun.muzzle);
        const Vec3 direction = normalized(aim - muzzle);
        inFlight_.push_back({muzzle + direction * laser_shot::length, direction});
    }
    secondsSinceShot_ = 0.0f;
    return true;
}

void Lasers::update(float seconds, const BoundsSphere& bounds)
{
    secondsSinceShot_ = std::min(secondsSinceShot_ + seconds, longAgo);
    const float step = laser_shot::speed * seconds;
    for (Laser& laser : inFlight_) {
        laser.head = laser.head + laser.direction * step;
        laser.flown += step;
    }
    const float range = laser_shot::rangeInRadii * bounds.radius;
    std::erase_if(inFlight_, [range](const Laser& laser) { return laser.flown >= range; });
}

void Lasers::clear()
{
    inFlight_.clear();
    secondsSinceShot_ = longAgo;
}

float Lasers::secondsSinceShot() const
{
    return secondsSinceShot_;
}

const std::vector<Laser>& Lasers::inFlight() const
{
    return inFlight_;
}
