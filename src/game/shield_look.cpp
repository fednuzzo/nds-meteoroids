#include "shield_look.h"

#include <algorithm>
#include <cmath>

float shieldOpacityAt(const Shield& shield, Vec3 towards)
{
    using namespace shield_look;
    const float since = shield.secondsSinceHit();
    if (since < shield::flashSeconds) {
        const float fading = 1.0f - since / shield::flashSeconds;
        // 1 where it was struck, 0 on the far side.
        const float near = (dot(towards, shield.hitDirection()) + 1.0f) / 2.0f;
        const float gathered = flashFloor + (1.0f - flashFloor) * std::pow(near, flashFocus);
        return flashOpacity * fading * fading * gathered;
    }
    return shield.charged() ? restingOpacity : 0.0f;
}
