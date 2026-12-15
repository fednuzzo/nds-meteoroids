#include "laser_look.h"

namespace laser_look {

float muzzleFlash(float seconds)
{
    if (seconds < 0.0f || seconds >= flashSeconds) {
        return 0.0f;
    }
    const float left = 1.0f - seconds / flashSeconds;
    return left * left;
}

} // namespace laser_look
