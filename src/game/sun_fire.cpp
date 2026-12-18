#include "sun_fire.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float pi = 3.14159265f;

float smooth(float from, float to, float value)
{
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace

SunFire::SunFire()
    : noise_(sun_fire::seed)
{
}

float SunFire::heatAt(float x, float y) const
{
    using namespace sun_fire;
    const float distance = std::sqrt(x * x + y * y);
    if (distance >= reach) {
        return 0.0f;
    }
    // Taken round a circle, the noise joins up with itself; along the way
    // out it changes slowly, so its shapes stretch into tongues.
    const float safe = std::max(distance, 1e-4f);
    const Vec3 round{x / safe * tongues, y / safe * tongues, distance * 1.3f};
    const float broad = 0.5f + 0.5f * std::clamp(2.2f * noise_.fractal(round, 3), -1.0f, 1.0f);
    const float fine = noise_.fractal(round * 3.1f + Vec3{17.0f, 5.0f, 9.0f}, 4);

    const float tongue = shortestTongue + (longestTongue - shortestTongue) * broad * broad;
    const float burnt = (distance - flamesFrom) / tongue; // 0 at its root, 1 at its tip
    const float heat = 1.0f - burnt + 0.9f * fine * std::clamp(burnt, 0.0f, 1.0f);
    return std::clamp(heat, 0.0f, 1.0f) * (1.0f - smooth(0.75f * reach, reach, distance));
}

Rgb fireColour(float heat)
{
    const float h = std::clamp(heat, 0.0f, 1.0f);
    return {std::min(1.0f, 1.9f * h * h + 0.25f * h), 0.9f * std::pow(h, 2.4f),
        0.65f * std::pow(h, 5.0f)};
}

float heartAt(float distance)
{
    return 1.0f - smooth(sun_fire::heartEven, sun_fire::heartGone, distance);
}

std::vector<FireLayer> fireLayers(float seconds)
{
    using namespace sun_fire;
    std::vector<FireLayer> alive;
    for (int i = 0; i < layers; ++i) {
        const float lives = seconds / lifeSeconds + static_cast<float>(i) / static_cast<float>(layers);
        const float born = std::floor(lives);
        const float age = lives - born;
        // Each life starts turned another way, so no flame comes back.
        const float which = static_cast<float>(i) + born * static_cast<float>(layers);
        FireLayer layer;
        layer.size = sizeAtBirth + (sizeAtDeath - sizeAtBirth) * age;
        layer.flipped = i % 2 == 1;
        layer.turnDegrees = std::fmod(137.5f * which, 360.0f)
            + (layer.flipped ? -1.0f : 1.0f) * turnInLifeDegrees * age;
        const float wave = std::sin(pi * age);
        layer.strength = wave * wave * 2.0f / static_cast<float>(layers);
        alive.push_back(layer);
    }
    return alive;
}
