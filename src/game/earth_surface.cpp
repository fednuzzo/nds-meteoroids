#include "earth_surface.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

constexpr float pi = 3.14159265f;

float smooth(float from, float to, float value)
{
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

// `point` pushed about by the noise, so that shapes drawn from it bend and
// curl rather than sit round and even.
Vec3 bent(const Noise& noise, Vec3 point, float by)
{
    return point
        + Vec3{noise.fractal(point + Vec3{11.3f, 0.0f, 0.0f}, 3),
              noise.fractal(point + Vec3{0.0f, 27.1f, 0.0f}, 3),
              noise.fractal(point + Vec3{0.0f, 0.0f, 41.7f}, 3)}
            * by;
}

} // namespace

EarthSurface::EarthSurface(unsigned int seed)
    : ground_(seed)
    , climate_(seed + 1u)
    , clouds_(seed + 2u)
{
    // The storms lie in two belts, north and south, and turn opposite ways.
    std::mt19937 random(seed + 3u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    for (int i = 0; i < earth_surface::cyclones; ++i) {
        const float side = i % 2 == 0 ? 1.0f : -1.0f;
        const float latitude = side * (0.28f + 0.65f * unit(random));
        const float longitude = 2.0f * pi * unit(random);
        const Vec3 middle{std::cos(latitude) * std::cos(longitude), std::sin(latitude),
            std::cos(latitude) * std::sin(longitude)};
        cyclones_.push_back({middle, 0.10f + 0.14f * unit(random), side * (3.0f + 2.5f * unit(random))});
    }
}

float EarthSurface::heightAt(Vec3 direction) const
{
    const Vec3 point = bent(ground_, direction * 1.35f, 0.55f);
    return ground_.fractal(point, 8) * 1.6f;
}

float EarthSurface::cloudAt(Vec3 direction) const
{
    // Wound round the storms, more the nearer to their middle.
    Vec3 wound = direction;
    float storm = 0.0f;
    for (const Cyclone& cyclone : cyclones_) {
        const float away = length(direction - cyclone.middle) / cyclone.size;
        if (away < 3.0f) {
            const float near = std::exp(-away * away);
            wound = rotated(wound, cyclone.middle, cyclone.twist * near);
            storm = std::max(storm, near * smooth(0.05f, 0.25f, away)); // a clear eye
        }
    }
    // Belts of them: thick over the equator and where the storms pass, thin
    // over the deserts between.
    const float north = std::abs(direction.y);
    const float belts = 0.16f * std::exp(-std::pow(north / 0.13f, 2.0f))
        - 0.17f * std::exp(-std::pow((north - 0.40f) / 0.13f, 2.0f))
        + 0.14f * std::exp(-std::pow((north - 0.80f) / 0.16f, 2.0f));
    const Vec3 stretched{wound.x * 2.1f, wound.y * 3.4f, wound.z * 2.1f};
    const float billows = clouds_.fractal(bent(clouds_, stretched, 0.7f), 6) * 1.7f;
    return smooth(0.02f, 0.62f, billows + belts + 0.45f * storm);
}

EarthPlace EarthSurface::at(Vec3 direction) const
{
    using namespace earth_surface;
    EarthPlace place;
    const float height = heightAt(direction) - seaLevel;
    const float north = std::abs(direction.y); // 0 the equator, 1 a pole
    const float wander = climate_.fractal(direction * 3.0f, 4);
    const float detail = climate_.fractal(direction * 22.0f, 4);
    place.land = height > 0.0f;

    Rgb ground;
    if (place.land) {
        const Rgb forest{0.055f, 0.155f, 0.045f};
        const Rgb savanna{0.33f, 0.31f, 0.13f};
        const Rgb desert{0.66f, 0.50f, 0.30f};
        const Rgb meadow{0.13f, 0.23f, 0.07f};
        const Rgb taiga{0.09f, 0.15f, 0.08f};
        const Rgb tundra{0.33f, 0.30f, 0.23f};
        const Rgb rock{0.36f, 0.30f, 0.24f};
        const Rgb snow{0.90f, 0.92f, 0.95f};
        // From the equator to the pole, the belts' edges wandering.
        const float belt = north + 0.13f * wander;
        ground = blend(forest, savanna, smooth(0.10f, 0.24f, belt));
        const float dry = smooth(0.20f, 0.32f, belt) * (1.0f - smooth(0.50f, 0.60f, belt));
        ground = blend(ground, desert, dry * smooth(-0.25f, 0.20f, climate_.fractal(direction * 2.2f + Vec3{5.0f, 9.0f, 2.0f}, 4)));
        ground = blend(ground, meadow, smooth(0.50f, 0.62f, belt));
        ground = blend(ground, taiga, smooth(0.70f, 0.80f, belt));
        ground = blend(ground, tundra, smooth(0.84f, 0.90f, belt));
        ground = blend(ground, rock, smooth(0.32f, 0.55f, height + 0.10f * detail));
        ground = blend(ground, snow, smooth(0.62f, 0.74f, height + 0.10f * detail + 0.35f * north));
        ground = ground * (1.0f + 0.45f * detail);
    } else {
        const Rgb deep{0.010f, 0.040f, 0.140f};
        const Rgb open{0.016f, 0.075f, 0.215f};
        const Rgb shallow{0.050f, 0.260f, 0.340f};
        ground = blend(open, deep, smooth(0.10f, 0.60f, -height));
        ground = blend(shallow, ground, smooth(0.0f, 0.055f, -height));
    }

    // Ice: on the land sooner than on the sea, its edge broken.
    const float cold = north + 0.07f * wander + 0.04f * detail + (place.land ? 0.05f : 0.0f);
    place.ice = smooth(0.925f, 0.955f, cold);
    ground = blend(ground, {0.86f, 0.90f, 0.95f}, place.ice);

    // Cities: grains of light gathered where people live, near the coasts
    // and out of the ice, the deserts and the mountains.
    if (place.land && place.ice < 0.1f) {
        const float peopled = smooth(-0.18f, 0.22f, climate_.fractal(direction * 4.5f + Vec3{3.0f, 1.0f, 7.0f}, 3))
            * (1.0f - smooth(0.10f, 0.40f, height)) * (1.0f - smooth(0.80f, 0.88f, north));
        const float grains = smooth(0.05f, 0.42f, climate_.fractal(direction * 60.0f, 2));
        place.nightLights = Rgb{1.0f, 0.74f, 0.38f} * (peopled * (0.06f + 1.2f * grains));
    }

    place.cloud = cloudAt(direction);
    place.colour = blend(ground, {0.93f, 0.95f, 0.98f}, 0.94f * place.cloud);
    place.nightLights = place.nightLights * (1.0f - 0.7f * place.cloud);
    return place;
}

Vec3 earthDirection(float across, float down)
{
    const float longitude = 2.0f * pi * across;
    const float fromNorth = pi * down;
    const float level = std::sin(fromNorth);
    return {level * std::cos(longitude), std::cos(fromNorth), level * std::sin(longitude)};
}

Rgb earthDaylight(float facing)
{
    // The air carries the light a little past where the sun has set, and
    // reddens it there.
    const float day = smooth(-0.10f, 0.28f, facing) * (0.30f + 0.70f * std::max(facing, 0.0f));
    const float dusk = std::exp(-std::pow((facing - 0.04f) / 0.10f, 2.0f));
    const float sunlight = 1.45f * day;
    return Rgb{sunlight + 0.10f * dusk, sunlight * (1.0f - 0.10f * dusk) + 0.035f * dusk,
               sunlight * (1.0f - 0.25f * dusk)}
        + Rgb{0.010f, 0.013f, 0.022f};
}

float earthNight(float facing)
{
    return 1.0f - smooth(-0.22f, 0.02f, facing);
}
