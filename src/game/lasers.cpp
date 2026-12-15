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
    for (Laser& laser : inFlight_) {
        laser.head = laser.head + laser.direction * (laser_shot::speed * seconds);
    }
    // Flying straight, a laser whose tail is out and going away never
    // comes back.
    std::erase_if(inFlight_, [&bounds](const Laser& laser) {
        const Vec3 fromCentre = laser.tail() - bounds.centre;
        return length(fromCentre) > bounds.radius && dot(fromCentre, laser.direction) > 0.0f;
    });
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
