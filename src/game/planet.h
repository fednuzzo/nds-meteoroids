#pragma once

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
struct PlanetSurface {
    std::vector<Vec3> points;
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;  // its own colour, before any light
    std::vector<std::array<unsigned short, 3>> triangles;
};

struct Planet {
    Vec3 centre;
    float radius = 1.0f; // of the smooth sphere, the sea
    PlanetSurface land;  // the uneven sphere
    PlanetSurface sea;   // the smooth sphere
};

// How uneven the land is: at most this share of the radius above or below
// the sea.
constexpr float earthRelief = 0.06f;

// Land and sea never come closer than this share of the radius, so that
// from afar the screen never wavers between the two along the coasts.
constexpr float coastGap = 0.004f;

// A planet like the Earth: blue seas, sandy coasts, green lowlands, brown
// hills, white peaks and polar caps. The same seed always gives the same
// planet. `splits` sets how fine its triangles are (see makeSphereMesh).
Planet makeEarthLikePlanet(Vec3 centre, float radius, unsigned int seed, int splits = 5);

// The colours of `surface` as the sun lights them, for a planet whose
// centre is at `centre`: its own colour times the light that reaches each
// point (ADR-12), never brighter than full.
std::vector<Rgb> litColours(const PlanetSurface& surface, Vec3 centre, const SceneLight& light);
