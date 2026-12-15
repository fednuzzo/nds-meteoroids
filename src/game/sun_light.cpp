#include "sun_light.h"

#include <algorithm>

Vec3 directionToSun(const SceneLight& light, Vec3 point)
{
    return normalized(light.sunPosition - point);
}

Rgb lightAt(const SceneLight& light, Vec3 point, Vec3 normal)
{
    const float facing = std::max(0.0f, dot(normal, directionToSun(light, point)));
    const Rgb ambient{light.ambient, light.ambient, light.ambient};
    return ambient + light.sunColour * (light.intensity * facing);
}
