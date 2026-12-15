#include "sun_light.h"

#include <algorithm>
#include <cmath>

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

float shineAt(const SceneLight& light, Vec3 point, Vec3 normal, Vec3 eye, float shininess)
{
    const Vec3 toSun = directionToSun(light, point);
    if (dot(normal, toSun) <= 0.0f) {
        return 0.0f;
    }
    // Halfway between the sun and the eye: the surface mirrors the sun into
    // the eye when it faces exactly that way.
    const Vec3 halfway = normalized(toSun + normalized(eye - point));
    return std::pow(std::max(0.0f, dot(normal, halfway)), shininess);
}
