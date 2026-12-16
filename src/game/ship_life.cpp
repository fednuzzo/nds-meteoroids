#include "ship_life.h"

#include <algorithm>

bool ShipLife::alive() const
{
    return alive_;
}

void ShipLife::destroy(Vec3 where)
{
    alive_ = false;
    ++destroyed_;
    wreckAt_ = where;
    secondsSinceDestroyed_ = 0.0f;
}

bool ShipLife::update(float seconds, bool centreIsClear)
{
    if (seconds > 0.0f) {
        secondsSinceDestroyed_ = std::min(secondsSinceDestroyed_ + seconds, longAgo);
    }
    if (!alive_ && secondsSinceDestroyed_ >= ship_life::returnSeconds && centreIsClear) {
        alive_ = true;
        return true;
    }
    return false;
}

int ShipLife::destroyed() const
{
    return destroyed_;
}

Vec3 ShipLife::wreckAt() const
{
    return wreckAt_;
}

float ShipLife::secondsSinceDestroyed() const
{
    return secondsSinceDestroyed_;
}

void ShipLife::reset()
{
    *this = ShipLife{};
}

float wreckFlashStrength(float seconds)
{
    if (seconds < 0.0f || seconds >= ship_life::flashSeconds) {
        return 0.0f;
    }
    const float left = 1.0f - seconds / ship_life::flashSeconds;
    return left * left;
}
