#include "lasers.h"

#include <algorithm>
#include <functional>

bool Lasers::canFire() const
{
    return secondsSinceShot_ >= laser_shot::secondsBetweenShots;
}

bool Lasers::fire(const ShipModel& model, const ShipPose& pose, Vec3 aim)
{
    if (!canFire()) {
        return false;
    }
    ++shots_;
    for (const ShipGun& gun : model.guns) {
        const Vec3 muzzle = pose.toScene(gun.muzzle);
        const Vec3 direction = normalized(aim - muzzle);
        Laser laser;
        laser.head = muzzle + direction * laser_shot::length;
        laser.direction = direction;
        laser.shot = shots_;
        laser.previousHead = laser.head; // so far it has swept only itself
        inFlight_.push_back(laser);
    }
    secondsSinceShot_ = 0.0f;
    return true;
}

void Lasers::update(float seconds, const BoundsSphere& bounds)
{
    secondsSinceShot_ = std::min(secondsSinceShot_ + seconds, longAgo);
    const float step = laser_shot::speed * seconds;
    for (Laser& laser : inFlight_) {
        laser.previousHead = laser.head;
        laser.head = laser.head + laser.direction * step;
        laser.flown += step;
    }
    const float range = laser_shot::rangeInRadii * bounds.radius;
    std::erase_if(inFlight_, [range](const Laser& laser) { return laser.flown >= range; });
}

void Lasers::removeAt(std::vector<std::size_t> indices)
{
    // From the back, so the places still to remove do not shift.
    std::sort(indices.begin(), indices.end(), std::greater<>());
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
    for (const std::size_t index : indices) {
        if (index < inFlight_.size()) {
            inFlight_.erase(inFlight_.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }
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
