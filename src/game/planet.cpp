#include "planet.h"

#include "noise.h"

#include <algorithm>
#include <cmath>

namespace {

// How the land's noise is read: features about a third of the planet wide,
// with five layers of finer detail.
constexpr float landFrequency = 1.6f;
constexpr int landOctaves = 5;
// Pushes the noise down a little, so that there is more sea than land.
constexpr float seaBias = 0.08f;
// Above this height (as a share of earthRelief) the land is snow.
constexpr float snowLine = 0.7f;
// Closer to the poles than this (the height of the point on a sphere of
// radius 1), land and sea are ice.
constexpr float polarCap = 0.88f;

constexpr Rgb deepSea{0.06f, 0.18f, 0.45f};
constexpr Rgb shallowSea{0.10f, 0.32f, 0.62f};
constexpr Rgb polarIce{0.86f, 0.90f, 0.95f};
constexpr Rgb sand{0.82f, 0.76f, 0.56f};
constexpr Rgb lowland{0.22f, 0.50f, 0.18f};
constexpr Rgb highland{0.42f, 0.48f, 0.20f};
constexpr Rgb hills{0.45f, 0.34f, 0.22f};
constexpr Rgb snow{0.94f, 0.95f, 0.97f};

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

float clamp01(float value)
{
    return std::clamp(value, 0.0f, 1.0f);
}

// The colour of land at `height`, a share of earthRelief from 0 (the coast)
// up to about 1 (the highest peaks).
Rgb landColour(float height)
{
    if (height < 0.06f) {
        return sand;
    }
    if (height < 0.4f) {
        return blend(lowland, highland, (height - 0.06f) / 0.34f);
    }
    if (height < snowLine) {
        return blend(highland, hills, (height - 0.4f) / (snowLine - 0.4f));
    }
    return snow;
}

// Each point's outward direction, from the triangles round it: every
// triangle adds its own direction, weighted by its size.
std::vector<Vec3> normalsOf(const std::vector<Vec3>& points,
    const std::vector<std::array<unsigned short, 3>>& triangles)
{
    std::vector<Vec3> sums(points.size());
    for (const auto& [a, b, c] : triangles) {
        const Vec3 faceDirection = cross(points[b] - points[a], points[c] - points[a]);
        sums[a] = sums[a] + faceDirection;
        sums[b] = sums[b] + faceDirection;
        sums[c] = sums[c] + faceDirection;
    }
    for (Vec3& sum : sums) {
        sum = normalized(sum);
    }
    return sums;
}

} // namespace

Planet makeEarthLikePlanet(Vec3 centre, float radius, unsigned int seed, int splits)
{
    const SphereMesh sphere = makeSphereMesh(splits);
    const Noise noise(seed);

    Planet planet;
    planet.centre = centre;
    planet.radius = radius;

    // The sea: the smooth sphere, a little darker where the land beneath
    // it is deep, and ice towards the poles.
    planet.sea.triangles = sphere.triangles;
    planet.land.triangles = sphere.triangles;
    for (const Vec3& direction : sphere.points) {
        const float landNoise = noise.fractal(direction * landFrequency, landOctaves) - seaBias;
        const bool polar = std::abs(direction.y) > polarCap;

        planet.sea.points.push_back(direction * radius);
        planet.sea.normals.push_back(direction);
        planet.sea.colours.push_back(polar
                ? polarIce
                : blend(deepSea, shallowSea, clamp01(1.0f + landNoise * 4.0f)));

        // The land: above the sea where the noise is high, below it where
        // it is low, and never too close to it.
        float height = earthRelief * landNoise;
        height += height >= 0.0f ? coastGap : -coastGap;
        planet.land.points.push_back(direction * (radius * (1.0f + height)));
        planet.land.colours.push_back(polar ? polarIce : landColour(height / earthRelief));
    }
    planet.land.normals = normalsOf(planet.land.points, planet.land.triangles);
    return planet;
}

std::vector<Rgb> litColours(const PlanetSurface& surface, Vec3 centre, const SceneLight& light)
{
    std::vector<Rgb> lit;
    lit.reserve(surface.points.size());
    for (std::size_t i = 0; i < surface.points.size(); ++i) {
        const Rgb seen = surface.colours[i]
            * lightAt(light, centre + surface.points[i], surface.normals[i]);
        lit.push_back({clamp01(seen.red), clamp01(seen.green), clamp01(seen.blue)});
    }
    return lit;
}
