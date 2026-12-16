#include "home_arrow.h"

#include <algorithm>
#include <cmath>

ScreenDirection homeArrowDirection(const ViewPoint& view, Vec3 target)
{
    const Vec3 toTarget = target - view.eye;
    const Vec3 right = normalized(cross(view.forward, view.up));
    const Vec3 up = normalized(cross(right, view.forward));
    const float across = dot(toTarget, right);
    const float above = dot(toTarget, up);
    const float flat = std::sqrt(across * across + above * above);
    if (flat < 1e-4f * std::max(1.0f, length(toTarget))) {
        return {}; // straight ahead or right behind: down
    }
    return {across / flat, -above / flat};
}

bool showHomeArrow(float distanceFromCentre, float defenceRadius)
{
    return distanceFromCentre > defenceRadius;
}

std::string homeDistanceText(float distanceFromCentre)
{
    return std::to_string(static_cast<int>(std::lround(distanceFromCentre)));
}

float defenceSphereEmphasis(float distanceFromCentre, float defenceRadius, float explorationRadius)
{
    if (distanceFromCentre <= defenceRadius || explorationRadius <= defenceRadius) {
        return 0.0f;
    }
    return std::clamp(
        (distanceFromCentre - defenceRadius) / (explorationRadius - defenceRadius), 0.0f, 1.0f);
}

int extraRingsFor(float emphasis)
{
    return static_cast<int>(std::lround(
        std::clamp(emphasis, 0.0f, 1.0f) * static_cast<float>(defence_sphere_look::mostExtraRings)));
}
