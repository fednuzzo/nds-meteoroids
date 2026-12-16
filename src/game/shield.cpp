#include "shield.h"

#include <algorithm>

bool Shield::charged() const
{
    return charge_ >= 1.0f;
}

float Shield::charge() const
{
    return charge_;
}

void Shield::update(float seconds, Difficulty difficulty, bool insideDefence)
{
    if (seconds <= 0.0f) {
        return;
    }
    secondsSinceHit_ = std::min(secondsSinceHit_ + seconds, longAgo);
    if (insideDefence) {
        charge_ = std::min(charge_ + seconds / shieldRechargeSecondsOf(difficulty), 1.0f);
    }
}

void Shield::hit(Vec3 towards)
{
    charge_ = 0.0f;
    secondsSinceHit_ = 0.0f;
    hitDirection_ = towards;
}

float Shield::secondsSinceHit() const
{
    return secondsSinceHit_;
}

Vec3 Shield::hitDirection() const
{
    return hitDirection_;
}

void Shield::recharge(Vec3 towards)
{
    charge_ = 1.0f;
    secondsSinceHit_ = 0.0f;
    hitDirection_ = towards;
}

void Shield::reset()
{
    *this = Shield{};
}
