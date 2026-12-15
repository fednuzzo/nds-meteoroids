#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <vector>

// The player's ship, made by code (ADR-4): an arrowhead. Federico's recipe:
// a pyramid on a square base, its tip forward; one diagonal of the base cut
// to half its length; the two corners of that shorter diagonal pushed a
// little towards the tip. Two small cylinders, the guns, stand out on the
// side edges, nearer the tip.
// Plain C++: no raylib here, so it can be tested without a window.
//
// The ship's own frame: forward is -Z, up is +Y, right is +X. Its tip is at
// z = -bodyLength; the back corners of the base are at z = 0.

namespace ship_shape {

// From the middle to a wing's corner, and to the top (the shorter
// diagonal: half the other).
constexpr float halfSpan = 1.0f;
constexpr float halfHeight = halfSpan / 2.0f;
// From the back to the tip.
constexpr float bodyLength = 2.6f;
// How far the top and bottom corners are pushed towards the tip.
constexpr float notch = 0.22f * bodyLength;
// The guns: where along the side edge, from the tip, and how big. Each
// gun's base sits wholly inside the hull, so the barrel seems to come out
// of it, and reaches ahead of the hull's side.
constexpr float gunPlace = 0.35f;
constexpr float gunRadius = 0.05f;
constexpr float gunAhead = 0.45f;  // how far the barrel reaches ahead of its place
constexpr float gunBehind = 0.25f; // and behind it, into the hull
constexpr int gunSides = 12;

} // namespace ship_shape

// The hull's cross-section at depth `z`, between the tip and the pushed
// corners: a rhombus reaching `halfWidth` to the sides and `halfHeight` up
// and down.
struct HullSection {
    float halfWidth;
    float halfHeight;
};
HullSection hullSectionAt(float z);

// A gun: a cylinder along the ship's length.
struct ShipGun {
    Vec3 breech; // the back of the barrel's axis
    Vec3 muzzle; // the front, where shots will come out
    float radius = ship_shape::gunRadius;
};

struct ShipModel {
    std::vector<Vec3> points;
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;  // its own colour, before any light
    std::vector<std::array<unsigned short, 3>> triangles;
    int hullTriangles = 0;     // the first triangles are the hull's
    std::array<ShipGun, 2> guns; // left, then right
};

// The ship, with flat faces like a machined object, and its two guns.
ShipModel makeShipModel();

// Where the ship is and which way it points: forward and up, both of
// length 1 and at right angles.
struct ShipPose {
    Vec3 position;
    Vec3 forward{0.0f, 0.0f, -1.0f};
    Vec3 up{0.0f, 1.0f, 0.0f};

    Vec3 right() const { return cross(forward, up); }
    // A point of the ship's own frame, in the scene.
    Vec3 toScene(Vec3 own) const;
    // A direction of the ship's own frame, in the scene.
    Vec3 turnedToScene(Vec3 own) const;
};

// How shiny the ship's white metal is: the sharpness of its glints and how
// strong they are.
constexpr float shipShininess = 32.0f;
constexpr float shipGlint = 0.8f;

// The colours of the ship in `pose` as seen from `eye`: its own colour lit
// by the sun and the ambient light, plus the sun's glint where a face
// mirrors the sun towards the eye (ADR-12). Never brighter than full.
std::vector<Rgb> litShip(const ShipModel& model, const ShipPose& pose, const SceneLight& light,
    Vec3 eye);
