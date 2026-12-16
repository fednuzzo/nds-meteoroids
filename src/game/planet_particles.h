#pragma once

#include "planet.h"
#include "planet_system.h"
#include "sun_light.h"
#include "vec3.h"

#include <vector>

// Clouds and dust round the planets of the system, few enough not to slow
// the game. Clouds float just above the Earth and the gas giant, in banks
// of soft puffs that veil the ground; a ring of dust, small soft lights,
// lies on the equator of one or two planets.
// Plain C++: no raylib here, so it can be tested without a window.
//
// A ring never reaches another planet. Like the orbits, it is kept apart by
// distances from the centre of the scene: a planet at distance d with a ring
// of outer radius R only ever lies between d - R and d + R from the centre,
// and no other planet, nor its ring, comes within that span.

enum class ParticleKind {
    Cloud, // lit like the ground below it: dark on the night side
    Dust,  // lit from either face, dark only in the planet's shadow
};

struct Particle {
    ParticleKind kind = ParticleKind::Cloud;
    Vec3 position;      // in the planet's own frame: centre at 0, north is +Y
    float size = 1.0f;  // across, in the scene's units
    float turn = 0.0f;  // how a puff is turned on the screen, in degrees
    Rgb colour{1.0f, 1.0f, 1.0f};
};

// The particles of one planet, and how far its ring reaches (0: no ring).
struct PlanetParticles {
    std::vector<Particle> particles;
    float ringInner = 0.0f;
    float ringOuter = 0.0f;
};

namespace planet_particles {

// A cloud is a bank of puffs gathered round one place.
constexpr int earthCloudBanks = 35;
constexpr int gasCloudBanks = 20;
constexpr int puffsPerBank = 6;
constexpr int ringDust = 200;
constexpr int mostRings = 2;
// The most particles a system can have: two Earths and a gas giant with
// clouds, and two rings. Under a thousand.
constexpr int mostParticles =
    (2 * earthCloudBanks + gasCloudBanks) * puffsPerBank + mostRings * ringDust;

// A ring's edges, as many times the planet's radius.
constexpr float ringInnerEdge = 1.4f;
constexpr float smallestRingOuterEdge = 1.7f;
constexpr float largestRingOuterEdge = 2.3f;
// How high clouds float, as a share of the radius above the highest
// ground (the sea, for a gas giant); how big a puff is across, and how far
// the puffs of a bank spread, as shares of the radius. Puffs are kept small
// enough that two planets' clouds never meet (see planet_system's margin).
constexpr float cloudHeight = 0.01f;
constexpr float smallestPuff = 0.12f;
constexpr float largestPuff = 0.21f;
constexpr float bankSpread = 0.16f;
// Room kept between a ring and any other planet or ring.
constexpr float ringMargin = 16.0f;
// No ring comes nearer than this to the centre of the scene: well beyond
// the exploration sphere (radius 200), where the player flies.
constexpr float ringClosestToCentre = 320.0f;

} // namespace planet_particles

// The clouds and rings of the system planned from `seed` (the same seed as
// the system's), one entry for each planet, in the same order. The same
// seed always gives the same particles.
std::vector<PlanetParticles> makePlanetParticles(const std::vector<PlanetPlan>& plans,
    unsigned int seed);

// How far from its centre a planet reaches: its highest ground, its clouds
// or its ring.
float planetReach(const PlanetPlan& plan, const PlanetParticles& particles);

// Where a particle of a planet in `pose` is, in the scene.
Vec3 particleInScene(const Particle& particle, const PlanetPose& pose);

// How much sunlight reaches a particle of a planet of `radius` in `pose`
// (ADR-12): a cloud like the ground beneath it, dust from either face; a
// particle in the shadow the planet casts gets only the ambient light.
Rgb particleLight(const Particle& particle, const PlanetPose& pose, float radius,
    const SceneLight& light);
