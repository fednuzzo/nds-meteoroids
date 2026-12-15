#include "planet_particles.h"

#include "noise.h"
#include "planet_recipe.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

using namespace planet_particles;

constexpr float fullTurn = 6.28318531f;

const Rgb earthCloud{1.0f, 1.0f, 1.0f};
const Rgb gasCloud{1.0f, 0.94f, 0.82f};
const Rgb dust{0.86f, 0.78f, 0.62f};

// How patchy the clouds are: they gather where this noise is above the
// threshold.
constexpr float cloudNoiseFrequency = 2.2f;
constexpr int cloudNoiseOctaves = 3;
constexpr float cloudThreshold = 0.12f;

// How big a grain of dust is, as a share of the planet's radius.
constexpr float smallestGrain = 0.05f;
constexpr float largestGrain = 0.09f;

float uniform(std::mt19937& random, float smallest, float largest)
{
    return std::uniform_real_distribution<float>(smallest, largest)(random);
}

// A direction picked evenly over the whole sphere.
Vec3 anyDirection(std::mt19937& random)
{
    const float height = uniform(random, -1.0f, 1.0f);
    const float around = uniform(random, 0.0f, fullTurn);
    const float across = std::sqrt(1.0f - height * height);
    return {across * std::cos(around), height, across * std::sin(around)};
}

// How high the highest ground of a planet can stand, as a share of its
// radius: its land's relief (with the rims of its craters), or nothing for
// a planet without land.
float highestGround(PlanetKind kind)
{
    const PlanetRecipe recipe = recipeFor(kind);
    if (!recipe.hasLand) {
        return 0.0f;
    }
    return recipe.relief * (1.0f + 0.35f * recipe.craterDepth) + coastGap;
}

// How many banks of clouds a planet of `kind` has.
int cloudBanksOf(PlanetKind kind)
{
    switch (kind) {
    case PlanetKind::Earth:
        return earthCloudBanks;
    case PlanetKind::Gas:
        return gasCloudBanks;
    case PlanetKind::Rocky:
    case PlanetKind::Ice:
        return 0;
    }
    return 0;
}

// A bank of puffs round `centre` (a direction), all at `height`.
void addBank(std::mt19937& random, const PlanetPlan& plan, Vec3 centre, float height, Rgb colour,
    std::vector<Particle>& particles)
{
    for (int i = 0; i < puffsPerBank; ++i) {
        const Vec3 nudge = anyDirection(random) * (bankSpread * uniform(random, 0.0f, 1.0f));
        Particle puff;
        puff.kind = ParticleKind::Cloud;
        puff.position = normalized(centre + nudge) * height;
        puff.size = plan.radius * uniform(random, smallestPuff, largestPuff);
        puff.turn = uniform(random, 0.0f, 360.0f);
        puff.colour = colour;
        particles.push_back(puff);
    }
}

void addClouds(std::mt19937& random, const PlanetPlan& plan, std::vector<Particle>& particles)
{
    const int banks = cloudBanksOf(plan.kind);
    if (banks == 0) {
        return;
    }
    const Noise patches(plan.surfaceSeed + 7u);
    const float height = plan.radius * (1.0f + highestGround(plan.kind) + cloudHeight);
    const Rgb colour = plan.kind == PlanetKind::Gas ? gasCloud : earthCloud;

    int made = 0;
    for (int tries = 0; made < banks && tries < 100 * banks; ++tries) {
        const Vec3 direction = anyDirection(random);
        if (patches.fractal(direction * cloudNoiseFrequency, cloudNoiseOctaves) < cloudThreshold) {
            continue; // clear sky here
        }
        addBank(random, plan, direction, height, colour, particles);
        ++made;
    }
}

void addRing(std::mt19937& random, const PlanetPlan& plan, PlanetParticles& planet)
{
    for (int i = 0; i < ringDust; ++i) {
        // Two draws averaged: the dust is thickest in the middle of the ring.
        const float across = (uniform(random, 0.0f, 1.0f) + uniform(random, 0.0f, 1.0f)) / 2.0f;
        const float distance = planet.ringInner + across * (planet.ringOuter - planet.ringInner);
        const float around = uniform(random, 0.0f, fullTurn);
        const float shade = uniform(random, 0.8f, 1.1f);

        Particle grain;
        grain.kind = ParticleKind::Dust;
        grain.position = {distance * std::cos(around),
            plan.radius * uniform(random, -0.01f, 0.01f), distance * std::sin(around)};
        grain.size = plan.radius * uniform(random, smallestGrain, largestGrain);
        grain.colour = dust * shade;
        planet.particles.push_back(grain);
    }
}

} // namespace

float planetReach(const PlanetPlan& plan, const PlanetParticles& particles)
{
    float reach = plan.radius * (1.0f + highestGround(plan.kind));
    for (const Particle& particle : particles.particles) {
        reach = std::max(reach, length(particle.position) + particle.size / 2.0f);
    }
    return reach;
}

std::vector<PlanetParticles> makePlanetParticles(const std::vector<PlanetPlan>& plans,
    unsigned int seed)
{
    std::mt19937 random(seed + 5000u);
    std::vector<PlanetParticles> system(plans.size());
    for (std::size_t i = 0; i < plans.size(); ++i) {
        addClouds(random, plans[i], system[i].particles);
    }

    // Rings: the gas giant first, if there is one, then the rocky and icy
    // planets in an order of their own. The first ring that fits is always
    // made; a second one only now and then.
    std::vector<std::size_t> candidates;
    for (std::size_t i = 0; i < plans.size(); ++i) {
        if (plans[i].kind == PlanetKind::Rocky || plans[i].kind == PlanetKind::Ice) {
            candidates.push_back(i);
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), random);
    for (std::size_t i = 0; i < plans.size(); ++i) {
        if (plans[i].kind == PlanetKind::Gas) {
            candidates.insert(candidates.begin(), i);
        }
    }

    int rings = 0;
    for (std::size_t i : candidates) {
        const PlanetPlan& plan = plans[i];
        // The room round this planet: up to the nearest reach of any other
        // planet, and never close to the player.
        float room = plan.orbit.distance - ringClosestToCentre;
        for (std::size_t j = 0; j < plans.size(); ++j) {
            if (j != i) {
                const float apart = std::abs(plan.orbit.distance - plans[j].orbit.distance);
                room = std::min(room, apart - planetReach(plans[j], system[j]) - ringMargin);
            }
        }
        // The grains at the outer edge stick out by half their size.
        room -= largestGrain / 2.0f * plan.radius;
        const float largest = std::min(room, largestRingOuterEdge * plan.radius);
        const float smallest = smallestRingOuterEdge * plan.radius;
        const bool wanted = rings == 0 || uniform(random, 0.0f, 1.0f) < 0.4f;
        if (rings >= mostRings || largest < smallest || !wanted) {
            continue;
        }
        system[i].ringInner = ringInnerEdge * plan.radius;
        system[i].ringOuter = uniform(random, smallest, largest);
        addRing(random, plan, system[i]);
        ++rings;
    }
    return system;
}

Vec3 particleInScene(const Particle& particle, const PlanetPose& pose)
{
    return pose.centre + turnedToWorld(pose, particle.position);
}

Rgb particleLight(const Particle& particle, const PlanetPose& pose, float radius,
    const SceneLight& light)
{
    const Vec3 offset = turnedToWorld(pose, particle.position);
    const Vec3 place = pose.centre + offset;
    const Vec3 toSun = directionToSun(light, place);
    const Rgb ambient{light.ambient, light.ambient, light.ambient};

    // In the planet's shadow: the way to the sun passes through the planet.
    const float along = -dot(offset, toSun);
    if (along > 0.0f && length(offset + toSun * along) < radius) {
        return ambient;
    }

    if (particle.kind == ParticleKind::Cloud) {
        return lightAt(light, place, normalized(offset));
    }
    // Dust shines from either face, most when its face meets the sun, and
    // a little even edge-on, as dust scatters light.
    const float facing = std::abs(dot(pose.spinAxis, toSun));
    return ambient + light.sunColour * (light.intensity * (0.35f + 0.65f * facing));
}
