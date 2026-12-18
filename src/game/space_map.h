#pragma once

#include "bonus.h"
#include "bounds_sphere.h"
#include "ring_gate.h"
#include "vec3.h"

#include <string>
#include <vector>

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

    // The sky, from near to far, all of it backdrop. The planets: the system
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
