#include "meteoroid.h"

#include "noise.h"
#include "planet_recipe.h"
#include "sphere_mesh.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {

constexpr std::array<float, meteoroidSizeCount> radii = {40.0f, 20.0f, 6.0f, 4.5f, 3.2f, 2.2f, 1.4f};

// The rock's tints: one is chosen for each meteoroid, between grey and brown.
constexpr Rgb greyRock{0.46f, 0.45f, 0.43f};
constexpr Rgb brownRock{0.47f, 0.38f, 0.30f};

// Spinning: from a slow drift to a lazy tumble.
constexpr float slowestSpin = 0.15f;
constexpr float fastestSpin = 0.6f;

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

Vec3 randomDirection(std::mt19937& random)
{
    std::normal_distribution<float> gauss(0.0f, 1.0f);
    for (;;) {
        const Vec3 v{gauss(random), gauss(random), gauss(random)};
        if (length(v) > 1e-3f) {
            return normalized(v);
        }
    }
}

} // namespace

float radiusOf(MeteoroidSize size)
{
    return radii[static_cast<std::size_t>(size)];
}

namespace {

int splitsOf(MeteoroidSize size)
{
    switch (size) {
    case MeteoroidSize::Colossal:
        return meteoroid_shape::colossalSplits;
    case MeteoroidSize::Huge:
        return meteoroid_shape::hugeSplits;
    default:
        return meteoroid_shape::splits;
    }
}

} // namespace

bool isHard(MeteoroidSize size)
{
    return size == MeteoroidSize::Colossal || size == MeteoroidSize::Huge;
}

MeteoroidShape makeMeteoroidShape(MeteoroidSize size, unsigned int seed)
{
    using namespace meteoroid_shape;
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    const Noise noise(seed);
    const Noise spots(seed + 7u);

    const bool hard = isHard(size);

    // A few craters scattered on the rock, or many smaller ones.
    std::vector<Crater> craters;
    const int craterCount = fewestCraters
        + static_cast<int>(unit(random) * static_cast<float>(mostCraters - fewestCraters + 1));
    for (int i = 0; i < std::min(craterCount, mostCraters); ++i) {
        craters.push_back({randomDirection(random), 0.35f + 0.4f * unit(random)});
    }
    if (hard) {
        craters.clear();
        for (int i = 0; i < hardCraters; ++i) {
            const float pick = unit(random);
            craters.push_back({randomDirection(random), 0.10f + 0.32f * pick * pick});
        }
    }

    // Squashed a little along one axis of its own.
    const Vec3 squashAxis = randomDirection(random);
    const float flattest = hard ? hardLeastSquash : leastSquash;
    const float squash = flattest + (1.0f - flattest) * unit(random);
    const Rgb tint = blend(greyRock, brownRock, unit(random));

    const float radius = radiusOf(size);
    const SphereMesh sphere = makeSphereMesh(splitsOf(size));
    MeteoroidShape shape;
    shape.triangles = sphere.triangles;
    for (const Vec3& direction : sphere.points) {
        const float lump = noise.fractal(direction * (hard ? hardFrequency : frequency), hard ? hardOctaves : octaves)
            + craterShape(craters, craterDepth, direction);
        Vec3 point = direction * (radius * (1.0f + (hard ? hardRelief : relief) * lump));
        point = point - squashAxis * (dot(point, squashAxis) * (1.0f - squash));
        shape.points.push_back(point);

        // Higher rock a little lighter, with darker and lighter patches.
        const float patch = spots.fractal(direction * 3.0f, 3);
        const float shade = std::clamp(0.85f + 0.35f * lump + 0.2f * patch, 0.55f, 1.15f);
        shape.colours.push_back(tint * shade);
    }
    shape.normals = surfaceNormals(shape.points, shape.triangles);
    return shape;
}

PlanetPose Meteoroid::pose() const
{
    PlanetPose pose;
    pose.centre = position;
    pose.spinAxis = spinAxis;
    pose.spinAngle = spinAngle;
    return pose;
}

Meteoroid makeMeteoroid(int id, MeteoroidSize size, unsigned int seed, Vec3 position)
{
    // Its own stream of chance, apart from the one that shapes its rock.
    std::mt19937 random(seed ^ 0x9e3779b9u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    Meteoroid meteoroid;
    meteoroid.id = id;
    meteoroid.size = size;
    meteoroid.seed = seed;
    meteoroid.position = position;
    meteoroid.spinAxis = randomDirection(random);
    meteoroid.spinSpeed = slowestSpin + (fastestSpin - slowestSpin) * unit(random);
    meteoroid.spinAngle = 2.0f * std::numbers::pi_v<float> * unit(random);
    return meteoroid;
}

void spin(Meteoroid& meteoroid, float seconds)
{
    const float turn = 2.0f * std::numbers::pi_v<float>;
    meteoroid.spinAngle = std::fmod(meteoroid.spinAngle + meteoroid.spinSpeed * seconds, turn);
}
