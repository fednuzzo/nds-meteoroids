#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <cstddef>
#include <functional>
#include <vector>

// A few tools to build a model by code the way a modeller would
// (NDS-METEOR-119): a skin stretched over cross-sections, solids turned on a
// lathe, a half mirrored into a whole, and edges kept sharp or smoothed
// according to their angle.
// Plain C++: no raylib here, so it can be tested without a window.

// What a piece of surface looks like.
struct Paint {
    Rgb colour;
    Rgb glow{}; // light of its own, over the sun's: a nozzle, a lamp
};

// The model, ready to be lit and drawn. Triangles are wound anticlockwise
// seen from outside, and share the points that are the same in everything.
struct KitMesh {
    std::vector<Vec3> points;
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;
    std::vector<Rgb> glows;
    std::vector<std::array<int, 3>> triangles;
};

class ModelKit {
public:
    using Section = std::vector<Vec3>;

    // A closed solid, its skin stretched from each section to the next. The
    // sections all have as many points, in the same order round; the two ends
    // are closed with a flat face. `paint` says how the skin looks between
    // section `along` and the next, at the side from point `round` to the
    // next; the ends look as the skin beside them.
    void loft(const std::vector<Section>& sections,
        const std::function<Paint(int along, int round)>& paint);
    void loft(const std::vector<Section>& sections, Paint paint);

    // A closed solid turned on a lathe, its axis along Z through `centre`:
    // each ring is at `z` from it, `radius` wide, and painted as it says from
    // there to the next. It starts and ends on the axis, or is closed flat.
    struct Ring {
        float z;
        float radius;
        Paint paint;
    };
    void lathe(Vec3 centre, const std::vector<Ring>& rings, int sides);

    // How much there is so far: what is made from here on can be mirrored.
    std::size_t mark() const;
    // Adds the mirror image, left for right, of all that was made since.
    void mirrorFrom(std::size_t mark);

    // Moves all that was made so far.
    void shift(Vec3 by);

    // The whole model. Where two faces of the same solid meet at less than
    // `creaseDegrees` the edge is smoothed, else it stays sharp.
    KitMesh finish(float creaseDegrees) const;

private:
    struct Face {
        std::array<Vec3, 3> corners;
        Paint paint;
        int solid;
    };
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Paint paint);
    void triangle(Vec3 a, Vec3 b, Vec3 c, Paint paint);
    // Turns the solid made since `first` to face outwards, if it does not.
    void faceOut(std::size_t first);

    std::vector<Face> faces_;
    int solids_ = 0;
};

// A wing's cross-section, from its leading edge to its trailing one, thickest
// along `up` (whose length is how thick it is above; less below).
ModelKit::Section wingSection(Vec3 leading, Vec3 trailing, Vec3 up);
// The same places of every wing section: which side is the flap's, on top
// and below, and which are the thin gaps before it.
bool isFlap(int round);
bool isFlapGap(int round);

// A box's cross-section with its corners cut, facing along Z.
ModelKit::Section cutBoxSection(Vec3 centre, float halfWidth, float halfHeight, float cut);
