#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <vector>

// The player's ship as the game uses it: the NDS88 (src/game/nds88), with
// its two guns, its place in the scene and its light.
// Plain C++: no raylib here, so it can be tested without a window.
//
// The ship's own frame: forward is -Z, up is +Y, right is +X, its middle at 0.

// A gun: its barrel's axis, along the ship's length.
struct ShipGun {
    Vec3 breech; // the back of the barrel
    Vec3 muzzle; // the front, where shots come out
};

struct ShipModel {
    std::vector<Vec3> points;
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;  // its own colour, before any light
    std::vector<Rgb> glows;    // the light of its own: the engines' fire
    std::vector<std::array<unsigned short, 3>> triangles;
    std::array<ShipGun, 2> guns; // left, then right
    // Its outline in a few triangles, to tell quickly whether it is in the
    // way of something.
    std::vector<std::array<Vec3, 3>> outline;
};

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

// How shiny the ship's metal is: the sharpness of its glints and how
// strong they are.
constexpr float shipShininess = 32.0f;
constexpr float shipGlint = 0.8f;

// The colours of the ship in `pose` as seen from `eye`: its own colour lit
// by the sun and the ambient light, plus the sun's glint where a face
// mirrors the sun towards the eye (ADR-12), plus the light of its own. Never
// brighter than full.
std::vector<Rgb> litShip(const ShipModel& model, const ShipPose& pose, const SceneLight& light,
    Vec3 eye);
