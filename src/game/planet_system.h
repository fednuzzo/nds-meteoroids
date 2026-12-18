#pragma once

#include "planet.h"
#include "planet_recipe.h"
#include "vec3.h"

#include <vector>

// A small system of planets round the centre of the scene: from three to
// five of them, of different kinds, each turning very slowly on itself and
// going very slowly round the centre on an orbit of its own.
// Plain C++: no raylib here, so it can be tested without a window.
//
// Orbits never meet. Every orbit is a circle round the same centre, each at
// its own distance: two such circles, at distances d1 < d2, never come
// closer than d2 - d1, however their planes are tilted. The distances are
// chosen so that between two neighbouring orbits there is always more room
// than the two planets' radii together, so two planets can never touch.

// The way a planet goes round the centre of the scene.
struct Orbit {
    float distance = 0.0f;           // from the centre to the planet's centre
    Vec3 axis{0.0f, 1.0f, 0.0f};     // at right angles to the orbit's plane, length 1
    Vec3 start{1.0f, 0.0f, 0.0f};    // where the planet is at time 0, length 1
    float periodSeconds = 1.0f;      // one full turn round the centre
};

// The way a planet turns on itself.
struct Spin {
    Vec3 axis{0.0f, 1.0f, 0.0f}; // length 1
    float periodSeconds = 1.0f;  // one full turn
};

// What a planet of the system is, before any triangle is made: cheap to
// work out, so the rules of the system can be tried on many seeds.
struct PlanetPlan {
    PlanetKind kind = PlanetKind::Earth;
    float radius = 1.0f;
    unsigned int surfaceSeed = 0;
    Orbit orbit;
    Spin spin;
};

// A planet of the system: its plan and its two spheres. The Earth has none:
// it is a picture laid on a smooth ball (src/game/earth_surface).
struct SystemPlanet {
    PlanetPlan plan;
    Planet planet; // made where its orbit starts
};

// The planet planned in `plan`, going round `centre`. `splits` sets how fine
// its triangles are (makeSphereMesh).
SystemPlanet makeSystemPlanet(const PlanetPlan& plan, Vec3 centre, int splits = 5);

namespace planet_system {

constexpr int fewestPlanets = 3;
constexpr int mostPlanets = 5;
// Distances from the centre of the scene to the planets' centres: far
// beyond the exploration sphere (radius 200), so the planets are backdrop.
constexpr float innermostOrbit = 480.0f;
constexpr float outermostOrbit = 1320.0f;
// Room left between two neighbouring planets, beyond their radii.
constexpr float orbitMargin = 32.0f;
// The largest planet of any kind.
constexpr float largestRadius = 120.0f;
// How far an orbit's plane, and a planet's own axis, may lean from level.
constexpr float largestOrbitTiltDegrees = 25.0f;
constexpr float largestSpinTiltDegrees = 30.0f;
// One turn round the centre: the farther the planet, the slower.
constexpr float shortestOrbitSeconds = 8.0f * 60.0f;
constexpr float longestOrbitSeconds = 20.0f * 60.0f;
// One turn on itself.
constexpr float shortestSpinSeconds = 3.0f * 60.0f;
constexpr float longestSpinSeconds = 8.0f * 60.0f;

} // namespace planet_system

// The smallest and largest radius of a planet of `kind`.
struct RadiusRange {
    float smallest;
    float largest;
};
RadiusRange radiusRangeOf(PlanetKind kind);

// The planets of the system, from the innermost orbit outwards. The same
// seed always gives the same system. The Earth is always there, with at
// least two other kinds and one gas giant at most. At time 0 the planets
// are spread all round; the Earth (the first, if there are two) stands as
// near as its orbit allows to `inView`, a direction from the centre, at its
// height or a little below, so it can be seen on entering the scene.
std::vector<PlanetPlan> planPlanetSystem(unsigned int seed, Vec3 inView);

// The system planned from `seed`, round `centre`, with the planets' two
// spheres made. `splits` sets how fine their triangles are (makeSphereMesh).
std::vector<SystemPlanet> makePlanetSystem(Vec3 centre, unsigned int seed, Vec3 inView,
    int splits = 5);

// Where a planet of the system round `centre` is after `seconds` of the
// scene's time, and how far it has turned on itself.
PlanetPose poseAt(const PlanetPlan& plan, Vec3 centre, float seconds);
