#pragma once

#include "vec3.h"

#include <array>
#include <vector>

// A sphere of radius 1 made of triangles, all of about the same size: an
// icosahedron whose faces are split again and again, each new point pushed
// out onto the sphere. Unlike a globe of meridians and parallels, it does
// not crowd its triangles at the poles.
// Plain C++: no raylib here, so it can be tested without a window.
struct SphereMesh {
    std::vector<Vec3> points;                         // all on the sphere
    std::vector<std::array<unsigned short, 3>> triangles; // anticlockwise seen from outside
};

// Each split turns every triangle into four: 20 x 4^splits triangles and
// 10 x 4^splits + 2 points. Five splits give 20,480 triangles.
SphereMesh makeSphereMesh(int splits);
