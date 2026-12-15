#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/planet_particles.h"

#include <cmath>

using Catch::Matchers::WithinAbs;
using namespace planet_particles;

namespace {

const Vec3 inView = normalized(Vec3{-0.4f, -0.12f, -0.9f});
constexpr unsigned int seedCount = 200;

float brightness(Rgb colour)
{
    return colour.red + colour.green + colour.blue;
}

PlanetPlan earthAt(float radius)
{
    PlanetPlan plan;
    plan.kind = PlanetKind::Earth;
    plan.radius = radius;
    plan.surfaceSeed = 7;
    plan.orbit.distance = 200.0f;
    return plan;
}

} // namespace

TEST_CASE("the same seed gives the same clouds and rings")
{
    const std::vector<PlanetPlan> plans = planPlanetSystem(11, inView);
    const std::vector<PlanetParticles> once = makePlanetParticles(plans, 11);
    const std::vector<PlanetParticles> again = makePlanetParticles(plans, 11);
    REQUIRE(once.size() == plans.size());
    for (std::size_t i = 0; i < once.size(); ++i) {
        REQUIRE(once[i].particles.size() == again[i].particles.size());
        REQUIRE(once[i].ringOuter == again[i].ringOuter);
        for (std::size_t k = 0; k < once[i].particles.size(); ++k) {
            REQUIRE(once[i].particles[k].position.x == again[i].particles[k].position.x);
        }
    }
}

TEST_CASE("only the Earth and the gas giant have clouds, just above their ground")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        const std::vector<PlanetParticles> system = makePlanetParticles(plans, seed);
        for (std::size_t i = 0; i < plans.size(); ++i) {
            int clouds = 0;
            for (const Particle& particle : system[i].particles) {
                if (particle.kind != ParticleKind::Cloud) {
                    continue;
                }
                ++clouds;
                const float height = length(particle.position) / plans[i].radius;
                REQUIRE(height > 1.0f);
                REQUIRE(height < 1.1f);
            }
            const bool cloudy = plans[i].kind == PlanetKind::Earth || plans[i].kind == PlanetKind::Gas;
            REQUIRE((clouds > 0) == cloudy);
        }
    }
}

TEST_CASE("clouds stand above the highest ground")
{
    for (PlanetKind kind : {PlanetKind::Earth, PlanetKind::Gas}) {
        PlanetPlan plan = earthAt(20.0f);
        plan.kind = kind;
        const Planet planet = makePlanet(recipeFor(kind), {}, plan.radius, plan.surfaceSeed, 3);
        float highest = plan.radius;
        for (const Vec3& point : planet.land.points) {
            highest = std::max(highest, length(point));
        }
        const std::vector<PlanetParticles> particles = makePlanetParticles({plan}, 3);
        for (const Particle& cloud : particles[0].particles) {
            REQUIRE(length(cloud.position) > highest);
        }
    }
}

TEST_CASE("a planet's reach covers its highest ground")
{
    for (unsigned int seed = 0; seed < 20; ++seed) {
        for (PlanetKind kind : {PlanetKind::Earth, PlanetKind::Rocky, PlanetKind::Gas, PlanetKind::Ice}) {
            PlanetPlan plan = earthAt(15.0f);
            plan.kind = kind;
            plan.surfaceSeed = seed;
            const Planet planet = makePlanet(recipeFor(kind), {}, plan.radius, seed, 3);
            const float reach = planetReach(plan, PlanetParticles{});
            for (const Vec3& point : planet.land.points) {
                REQUIRE(length(point) <= reach);
            }
        }
    }
}

TEST_CASE("rings lie on the equator, between their two edges")
{
    int ringed = 0;
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        const std::vector<PlanetParticles> system = makePlanetParticles(plans, seed);
        int rings = 0;
        for (std::size_t i = 0; i < plans.size(); ++i) {
            if (system[i].ringOuter == 0.0f) {
                continue;
            }
            ++rings;
            REQUIRE(plans[i].kind != PlanetKind::Earth);
            REQUIRE(system[i].ringOuter >= smallestRingOuterEdge * plans[i].radius - 1e-3f);
            REQUIRE(system[i].ringOuter <= largestRingOuterEdge * plans[i].radius + 1e-3f);
            for (const Particle& particle : system[i].particles) {
                if (particle.kind != ParticleKind::Dust) {
                    continue;
                }
                const Vec3 p = particle.position;
                REQUIRE(std::abs(p.y) <= 0.011f * plans[i].radius);
                const float out = std::sqrt(p.x * p.x + p.z * p.z);
                REQUIRE(out >= system[i].ringInner - 1e-3f);
                REQUIRE(out <= system[i].ringOuter + 1e-3f);
            }
        }
        REQUIRE(rings <= mostRings);
        ringed += rings > 0 ? 1 : 0;
    }
    REQUIRE(ringed > static_cast<int>(seedCount) / 2); // most systems have one
}

TEST_CASE("no planet, ring or cloud ever reaches another planet, nor the player")
{
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        const std::vector<PlanetParticles> system = makePlanetParticles(plans, seed);
        for (std::size_t i = 0; i < plans.size(); ++i) {
            const float reach = planetReach(plans[i], system[i]);
            REQUIRE(plans[i].orbit.distance - reach >= ringClosestToCentre - 1e-3f);
            for (std::size_t j = i + 1; j < plans.size(); ++j) {
                const float apart = std::abs(plans[i].orbit.distance - plans[j].orbit.distance);
                REQUIRE(apart > reach + planetReach(plans[j], system[j]));
            }
        }
    }
}

TEST_CASE("a system has fewer than a thousand particles")
{
    REQUIRE(mostParticles < 1000);
    for (unsigned int seed = 0; seed < seedCount; ++seed) {
        const std::vector<PlanetPlan> plans = planPlanetSystem(seed, inView);
        std::size_t count = 0;
        for (const PlanetParticles& planet : makePlanetParticles(plans, seed)) {
            count += planet.particles.size();
        }
        REQUIRE(count <= static_cast<std::size_t>(mostParticles));
    }
}

TEST_CASE("a particle follows its planet as it moves and turns")
{
    Particle particle;
    particle.position = {0.0f, 0.0f, 30.0f};
    PlanetPose pose;
    pose.centre = {100.0f, 0.0f, 0.0f};
    pose.spinAngle = 3.14159265f / 2.0f; // a quarter turn round straight up
    const Vec3 place = particleInScene(particle, pose);
    REQUIRE_THAT(place.x, WithinAbs(130.0, 1e-3));
    REQUIRE_THAT(place.y, WithinAbs(0.0, 1e-3));
    REQUIRE_THAT(place.z, WithinAbs(0.0, 1e-3));
}

TEST_CASE("a cloud on the sun's side is brighter than one on the far side")
{
    SceneLight light;
    PlanetPose pose;
    pose.centre = {0.0f, 0.0f, 0.0f};
    light.sunPosition = {450.0f, 0.0f, 0.0f};

    Particle day;
    day.position = {21.0f, 0.0f, 0.0f};
    Particle night;
    night.position = {-21.0f, 0.0f, 0.0f};
    const float dayLight = brightness(particleLight(day, pose, 20.0f, light));
    const float nightLight = brightness(particleLight(night, pose, 20.0f, light));
    REQUIRE(dayLight > 3.0f * nightLight);
}

TEST_CASE("dust in the planet's shadow gets only the ambient light")
{
    SceneLight light;
    PlanetPose pose;
    light.sunPosition = {450.0f, 0.0f, 0.0f};

    Particle inShadow;
    inShadow.kind = ParticleKind::Dust;
    inShadow.position = {-35.0f, 0.0f, 0.0f}; // straight behind the planet
    Particle inSun;
    inSun.kind = ParticleKind::Dust;
    inSun.position = {0.0f, 0.0f, 35.0f}; // to one side

    const Rgb shaded = particleLight(inShadow, pose, 20.0f, light);
    REQUIRE_THAT(shaded.red, WithinAbs(light.ambient, 1e-6));
    REQUIRE_THAT(shaded.green, WithinAbs(light.ambient, 1e-6));
    REQUIRE(brightness(particleLight(inSun, pose, 20.0f, light)) > 3.0f * brightness(shaded));
}
