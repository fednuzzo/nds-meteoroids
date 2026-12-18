#pragma once

#include "bonus.h"
#include "bounds_sphere.h"
#include "defence_corridor.h"
#include "defended_world.h"
#include "planet_recipe.h"
#include "ring_gate.h"
#include "vec3.h"

#include <optional>
#include <string>
#include <vector>

// A planet set in the sky of a map, far beyond the battle: what kind it is,
// where it stands, as a direction from the centre, and how wide it looks.
struct SkyPlanet {
    PlanetKind kind = PlanetKind::Earth;
    Vec3 towards{0.0f, 0.0f, -1.0f};
    float acrossDegrees = 6.0f;
    unsigned int seed = 1;
};

// A map: the place a flight happens in (NDS-METEOR-106). Its spheres, its
// sky and what is found there on entering. Only data: how the ship flies,
// the lasers, the meteoroids and the score are the flight's own
// (src/game/flight), the same in every map.
// Each map is made by its own function and shares nothing with the others,
// so changing one leaves the rest as they are. A map is cheap: its stars and
// planets are made only when a flight starts in it, and let go with it.
// Plain C++: no raylib here, so it can be tested without a window.
struct SpaceMap {
    std::string name;

    // The defence sphere, which the meteoroids cross; its centre is the
    // centre of the map, where the ship starts.
    BoundsSphere defence;
    // How far from the centre the ship can fly: the exploration sphere.
    float explorationRadius = 200.0f;

    // A map of defence has a world to protect, under the battle...
    std::optional<DefendedWorld> world;
    // ...and, in place of the defence sphere, the corridor the meteoroids
    // fall along towards it.
    std::optional<DefenceCorridor> corridor;
    // The planets in its sky, set one by one.
    std::vector<SkyPlanet> skyPlanets;

    // Without a world, the sky from near to far, all of it backdrop. The
    // planets: the system
    // made from this seed, with the Earth starting towards `earthTowards`,
    // as a direction from the centre.
    unsigned int planetSystemSeed = 2027;
    Vec3 earthTowards{-0.4f, -0.12f, -0.9f};
    // The sun, the only light of the scene (ADR-12), still, in this
    // direction from the centre.
    Vec3 sunTowards{0.55f, 0.35f, -0.75f};
    float sunDistance = 1800.0f;
    float sunRadius = 56.0f;
    // The stars, far beyond the sun, always the same ones.
    float distantStarRadius = 3200.0f;
    int distantStarCount = 700;
    unsigned int distantStarSeed = 2026;
    // How far the scene is drawn: the farthest stars, seen from the edge of
    // the exploration sphere, must be well within reach.
    float farthestDrawn = 5000.0f;

    // What is found there on entering, and again on starting over.
    std::vector<Vec3> buoys;
    std::vector<RingGate> rings;
    std::vector<Vec3> aliens;
    std::vector<Bonus> bonuses;
};

namespace debug_map {
// How far from the centre the four buoys under test wait.
constexpr float buoyDistance = 30.0f;
} // namespace debug_map

// The test bench, with the elements under test: four buoys round the start
// (left, right, above, behind), the tutorial's course of rings and its
// aliens, and a shield recharge ahead and below the way to the first ring.
SpaceMap debugMap();

// Where the tutorial is played: empty on entering, as each micro mission
// brings what it needs.
SpaceMap tutorialMap();

// The defence of the Moon: the Moon under the battle, the Earth over its
// horizon, the sun up on the right, low enough to draw the craters' shade.
SpaceMap moonDefenceMap();

// The maps that can be tried from "Debug" on the title, in the order of its
// menu. Every map made is added here.
std::vector<SpaceMap> debugMaps();
