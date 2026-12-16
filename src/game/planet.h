#pragma once

#include "planet_recipe.h"
#include "sphere_mesh.h"
#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <vector>

// A planet made of two spheres, as Federico put it: a smooth one (the sea)
// and, round it, an uneven one that rises above it here and there (the
// land). Where the uneven sphere stands out, it is land; where it stays
// below, the smooth sphere shows through. Shape, colours and light are all
// computed here; src/view/planet_view only hands them to raylib.
// Plain C++: no raylib here, so it can be tested without a window.

// One of the two spheres, in the planet's own frame: its centre is at 0.
// A kind of planet may have only one of them: the other is then empty.
struct PlanetSurface {
    std::vector<Vec3> points;
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;  // its own colour, before any light
    std::vector<std::array<unsigned short, 3>> triangles;
};

struct Planet {
    PlanetKind kind = PlanetKind::Earth;
    Vec3 centre; // where it was made; a planet that moves says where it is
                 // with a PlanetPose
    float radius = 1.0f; // of the smooth sphere, the sea
    PlanetSurface land;  // the uneven sphere
    PlanetSurface sea;   // the smooth sphere
};

// Each point's outward direction on a surface of triangles (anticlockwise
// seen from outside), from the triangles round it: every triangle adds its
// own direction, weighted by its size. Of length 1.
std::vector<Vec3> surfaceNormals(const std::vector<Vec3>& points,
    const std::vector<std::array<unsigned short, 3>>& triangles);

// Land and sea never come closer than this share of the radius, so that
// from afar the screen never wavers between the two along the coasts.
constexpr float coastGap = 0.004f;

// A planet made from `recipe` (src/game/planet_recipe). The same seed always
// gives the same planet. `splits` sets how fine its triangles are (see
// makeSphereMesh).
Planet makePlanet(const PlanetRecipe& recipe, Vec3 centre, float radius, unsigned int seed,
    int splits = 5);

// A planet like the Earth: blue seas, sandy coasts, green lowlands, brown
// hills, white peaks and polar caps.
Planet makeEarthLikePlanet(Vec3 centre, float radius, unsigned int seed, int splits = 5);

// Where a planet is at some moment, and how far it has turned on itself.
// The planet's own north (its +Y) lies along `spinAxis`, and the planet has
// turned `spinAngle` radians round it; its centre is at `centre`.
struct PlanetPose {
    Vec3 centre;
    Vec3 spinAxis{0.0f, 1.0f, 0.0f}; // length 1
    float spinAngle = 0.0f;

    bool operator==(const PlanetPose&) const = default;
};

// A direction of the planet's own frame as it points in the scene: first
// the planet's north is leant onto its spin axis, then the planet turns
// round that axis. The equator stays put while the planet turns.
Vec3 turnedToWorld(const PlanetPose& pose, Vec3 direction);
// The other way: a direction of the scene in the planet's own frame.
Vec3 turnedToOwn(const PlanetPose& pose, Vec3 direction);

// The colours of `surface` as the sun lights them, for a planet in `pose`:
// its own colour times the light that reaches each point (ADR-12), never
// brighter than full. The sun is brought into the planet's own frame, so
// the surface itself never has to be turned.
std::vector<Rgb> litColours(const PlanetSurface& surface, const PlanetPose& pose,
    const SceneLight& light);

// The same, for a planet that has not turned, with its centre at `centre`.
std::vector<Rgb> litColours(const PlanetSurface& surface, Vec3 centre, const SceneLight& light);
