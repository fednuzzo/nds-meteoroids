#include "planet.h"

#include "noise.h"

#include <algorithm>
#include <cmath>

namespace {

// Closer to the poles than this (the height of the point on a sphere of
// radius 1), a planet with polar caps is ice.
constexpr float polarCap = 0.88f;
// How the second noise, the one that draws cracks, is read.
constexpr float crackFrequency = 6.0f;
constexpr int crackOctaves = 3;
// How the noise that bends the bands is read.
constexpr float bandNoiseFrequency = 2.5f;
constexpr int bandNoiseOctaves = 4;

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

float clamp01(float value)
{
    return std::clamp(value, 0.0f, 1.0f);
}

// The colour of the bands at `direction`: by latitude, bent by the noise,
// blending smoothly from one band to the next.
Rgb bandColour(const PlanetRecipe& recipe, const Noise& noise, Vec3 direction)
{
    const float latitude = direction.y
        + recipe.bandWarp * noise.fractal(direction * bandNoiseFrequency, bandNoiseOctaves);
    const float place = (latitude + 1.0f) / 2.0f * recipe.bandCount;
    const float band = std::floor(place);
    const float within = place - band;
    const float smooth = within * within * (3.0f - 2.0f * within);
    const auto count = static_cast<int>(recipe.bands.size());
    const int first = ((static_cast<int>(band) % count) + count) % count;
    const int second = (first + 1) % count;
    return blend(recipe.bands[static_cast<std::size_t>(first)],
        recipe.bands[static_cast<std::size_t>(second)], smooth);
}

// Darkens `colour` along the cracks: thin lines where the second noise
// crosses zero.
Rgb withCracks(const PlanetRecipe& recipe, const Noise& cracks, Vec3 direction, Rgb colour)
{
    if (recipe.crackWidth <= 0.0f) {
        return colour;
    }
    const float closeness = std::abs(cracks.fractal(direction * crackFrequency, crackOctaves));
    if (closeness >= recipe.crackWidth) {
        return colour;
    }
    return blend(recipe.crackColour, colour, closeness / recipe.crackWidth);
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

Planet makePlanet(const PlanetRecipe& recipe, Vec3 centre, float radius, unsigned int seed,
    int splits)
{
    const SphereMesh sphere = makeSphereMesh(splits);
    const Noise noise(seed);
    const Noise cracks(seed + 1u);
    const std::vector<Crater> craters = cratersOf(recipe, seed);

    Planet planet;
    planet.kind = recipe.kind;
    planet.centre = centre;
    planet.radius = radius;
    if (recipe.hasSea) {
        planet.sea.triangles = sphere.triangles;
    }
    if (recipe.hasLand) {
        planet.land.triangles = sphere.triangles;
    }

    for (const Vec3& direction : sphere.points) {
        const float landNoise = noise.fractal(direction * recipe.frequency, recipe.octaves)
            - recipe.seaBias + craterShape(craters, recipe.craterDepth, direction);
        const bool polar = recipe.polarCaps && std::abs(direction.y) > polarCap;

        // The sea: the smooth sphere, a little darker where the land beneath
        // it is deep, or in bands; ice towards the poles.
        if (recipe.hasSea) {
            Rgb colour = recipe.bands.empty()
                ? blend(recipe.deepSea, recipe.shallowSea, clamp01(1.0f + landNoise * 4.0f))
                : bandColour(recipe, noise, direction);
            colour = withCracks(recipe, cracks, direction, colour);
            planet.sea.points.push_back(direction * radius);
            planet.sea.normals.push_back(direction);
            planet.sea.colours.push_back(polar ? recipe.capColour : colour);
        }

        // The land: above the sea where the noise is high, below it where
        // it is low, and never too close to it.
        if (recipe.hasLand) {
            float height = recipe.relief * landNoise;
            if (recipe.hasSea) {
                height += height >= 0.0f ? coastGap : -coastGap;
            }
            const Rgb colour = withCracks(recipe, cracks, direction,
                colourAt(recipe.landColours, height / recipe.relief));
            planet.land.points.push_back(direction * (radius * (1.0f + height)));
            planet.land.colours.push_back(polar ? recipe.capColour : colour);
        }
    }
    if (recipe.hasLand) {
        planet.land.normals = normalsOf(planet.land.points, planet.land.triangles);
    }
    return planet;
}

Planet makeEarthLikePlanet(Vec3 centre, float radius, unsigned int seed, int splits)
{
    return makePlanet(recipeFor(PlanetKind::Earth), centre, radius, seed, splits);
}

namespace {

// The turn that leans straight up onto `axis`: round which hinge, and how far.
struct Lean {
    Vec3 hinge;
    float angle = 0.0f;
};

Lean leanOnto(Vec3 axis)
{
    const Vec3 up{0.0f, 1.0f, 0.0f};
    const Vec3 hinge = cross(up, axis);
    if (length(hinge) < 1e-6f) {
        return {}; // already straight up (or straight down: not used)
    }
    return {normalized(hinge), std::acos(std::clamp(dot(up, axis), -1.0f, 1.0f))};
}

} // namespace

Vec3 turnedToWorld(const PlanetPose& pose, Vec3 direction)
{
    const Lean lean = leanOnto(pose.spinAxis);
    const Vec3 leant = lean.angle == 0.0f ? direction : rotated(direction, lean.hinge, lean.angle);
    return rotated(leant, pose.spinAxis, pose.spinAngle);
}

Vec3 turnedToOwn(const PlanetPose& pose, Vec3 direction)
{
    const Lean lean = leanOnto(pose.spinAxis);
    const Vec3 unturned = rotated(direction, pose.spinAxis, -pose.spinAngle);
    return lean.angle == 0.0f ? unturned : rotated(unturned, lean.hinge, -lean.angle);
}

std::vector<Rgb> litColours(const PlanetSurface& surface, const PlanetPose& pose,
    const SceneLight& light)
{
    // The sun as the planet sees it: moved and turned back into its frame.
    SceneLight seen = light;
    seen.sunPosition = turnedToOwn(pose, light.sunPosition - pose.centre);

    std::vector<Rgb> lit;
    lit.reserve(surface.points.size());
    for (std::size_t i = 0; i < surface.points.size(); ++i) {
        const Rgb colour = surface.colours[i] * lightAt(seen, surface.points[i], surface.normals[i]);
        lit.push_back({clamp01(colour.red), clamp01(colour.green), clamp01(colour.blue)});
    }
    return lit;
}

std::vector<Rgb> litColours(const PlanetSurface& surface, Vec3 centre, const SceneLight& light)
{
    PlanetPose pose;
    pose.centre = centre;
    return litColours(surface, pose, light);
}
