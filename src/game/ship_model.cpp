#include "ship_model.h"

#include <algorithm>
#include <cmath>

namespace {

using namespace ship_shape;

constexpr float fullTurn = 6.28318531f;

const Rgb hullWhite{0.90f, 0.92f, 0.95f};
const Rgb gunMetal{0.72f, 0.75f, 0.79f};

// A point well inside the hull: every face of the hull can see it, so a
// face's outward side is the one away from it.
const Vec3 insideHull{0.0f, 0.0f, -bodyLength / 2.0f};

unsigned short indexOf(std::size_t count)
{
    return static_cast<unsigned short>(count);
}

// A flat face: three points of its own, all with the face's normal.
void addFlatFace(ShipModel& model, Vec3 a, Vec3 b, Vec3 c, Rgb colour)
{
    Vec3 normal = normalized(cross(b - a, c - a));
    const Vec3 middle = (a + b + c) * (1.0f / 3.0f);
    if (dot(normal, middle - insideHull) < 0.0f) {
        std::swap(b, c); // wound the other way round: turn it to face out
        normal = normal * -1.0f;
    }
    const unsigned short first = indexOf(model.points.size());
    for (const Vec3& point : {a, b, c}) {
        model.points.push_back(point);
        model.normals.push_back(normal);
        model.colours.push_back(colour);
    }
    model.triangles.push_back({first, static_cast<unsigned short>(first + 1),
        static_cast<unsigned short>(first + 2)});
}

// A gun: a cylinder from `gun.breech` to `gun.muzzle`, along -Z, with its
// side smooth and its two ends flat.
void addGun(ShipModel& model, const ShipGun& gun)
{
    auto around = [&](int i, float z) {
        const float angle = fullTurn * static_cast<float>(i) / static_cast<float>(gunSides);
        return Vec3{gun.breech.x + gun.radius * std::cos(angle),
            gun.breech.y + gun.radius * std::sin(angle), z};
    };
    auto outward = [&](int i) {
        const float angle = fullTurn * static_cast<float>(i) / static_cast<float>(gunSides);
        return Vec3{std::cos(angle), std::sin(angle), 0.0f};
    };
    auto addPoint = [&](Vec3 point, Vec3 normal) {
        model.points.push_back(point);
        model.normals.push_back(normal);
        model.colours.push_back(gunMetal);
        return indexOf(model.points.size() - 1);
    };

    // The side: a ring at each end, each point with its own outward normal.
    std::vector<unsigned short> back;
    std::vector<unsigned short> front;
    for (int i = 0; i < gunSides; ++i) {
        back.push_back(addPoint(around(i, gun.breech.z), outward(i)));
        front.push_back(addPoint(around(i, gun.muzzle.z), outward(i)));
    }
    for (int i = 0; i < gunSides; ++i) {
        const auto next = static_cast<std::size_t>((i + 1) % gunSides);
        const auto here = static_cast<std::size_t>(i);
        // Seen from outside, anticlockwise.
        model.triangles.push_back({back[here], front[next], back[next]});
        model.triangles.push_back({back[here], front[here], front[next]});
    }

    // The two ends: flat discs, each with its own points.
    const Vec3 ahead{0.0f, 0.0f, -1.0f};
    const Vec3 behind{0.0f, 0.0f, 1.0f};
    const unsigned short muzzleMiddle = addPoint(gun.muzzle, ahead);
    const unsigned short breechMiddle = addPoint(gun.breech, behind);
    std::vector<unsigned short> muzzleRing;
    std::vector<unsigned short> breechRing;
    for (int i = 0; i < gunSides; ++i) {
        muzzleRing.push_back(addPoint(around(i, gun.muzzle.z), ahead));
        breechRing.push_back(addPoint(around(i, gun.breech.z), behind));
    }
    for (int i = 0; i < gunSides; ++i) {
        const auto next = static_cast<std::size_t>((i + 1) % gunSides);
        const auto here = static_cast<std::size_t>(i);
        model.triangles.push_back({muzzleMiddle, muzzleRing[next], muzzleRing[here]});
        model.triangles.push_back({breechMiddle, breechRing[here], breechRing[next]});
    }
}

} // namespace

ShipModel makeShipModel()
{
    const Vec3 tip{0.0f, 0.0f, -bodyLength};
    const Vec3 left{-halfSpan, 0.0f, 0.0f};
    const Vec3 right{halfSpan, 0.0f, 0.0f};
    const Vec3 top{0.0f, halfHeight, -notch};
    const Vec3 bottom{0.0f, -halfHeight, -notch};

    ShipModel model;
    // The four sides of the pyramid, from the tip.
    addFlatFace(model, tip, top, right, hullWhite);
    addFlatFace(model, tip, left, top, hullWhite);
    addFlatFace(model, tip, right, bottom, hullWhite);
    addFlatFace(model, tip, bottom, left, hullWhite);
    // The back, split along the short diagonal pushed forward: the notch
    // of the arrowhead.
    addFlatFace(model, left, bottom, top, hullWhite);
    addFlatFace(model, right, top, bottom, hullWhite);
    model.hullTriangles = static_cast<int>(model.triangles.size());

    // The guns lie along the side edges, from the tip to the wings, pointing
    // forward. Each is drawn in from its edge just enough for its base, a
    // circle, to sit wholly inside the hull: the barrel comes out of the
    // side and reaches ahead of it.
    for (int side = 0; side < 2; ++side) {
        const float outwards = side == 0 ? -1.0f : 1.0f;
        const float placeZ = -bodyLength * (1.0f - gunPlace);
        const float breechZ = placeZ + gunBehind;
        const HullSection section = hullSectionAt(breechZ);
        // How far in from the edge a circle of the gun's size fits: the
        // rhombus's side slopes, so it takes more than the radius.
        const float slope = section.halfWidth / section.halfHeight;
        const float inwards = 1.15f * gunRadius * std::sqrt(1.0f + slope * slope);
        const float x = outwards * (section.halfWidth - inwards);
        ShipGun gun;
        gun.breech = {x, 0.0f, breechZ};
        gun.muzzle = {x, 0.0f, placeZ - gunAhead};
        model.guns[static_cast<std::size_t>(side)] = gun;
        addGun(model, gun);
    }
    return model;
}

HullSection hullSectionAt(float z)
{
    // From the tip (nothing) back: the wings widen it all the way to the
    // back; the top and bottom corners stop growing at the pushed corners.
    const float fromTip = std::clamp(z + bodyLength, 0.0f, bodyLength);
    return {halfSpan * fromTip / bodyLength,
        halfHeight * std::min(1.0f, fromTip / (bodyLength - notch))};
}

Vec3 ShipPose::turnedToScene(Vec3 own) const
{
    return right() * own.x + up * own.y - forward * own.z;
}

Vec3 ShipPose::toScene(Vec3 own) const
{
    return position + turnedToScene(own);
}

std::vector<Rgb> litShip(const ShipModel& model, const ShipPose& pose, const SceneLight& light,
    Vec3 eye)
{
    auto clamp01 = [](float value) { return std::clamp(value, 0.0f, 1.0f); };
    std::vector<Rgb> lit;
    lit.reserve(model.points.size());
    for (std::size_t i = 0; i < model.points.size(); ++i) {
        const Vec3 point = pose.toScene(model.points[i]);
        const Vec3 normal = pose.turnedToScene(model.normals[i]);
        const Rgb colour = model.colours[i] * lightAt(light, point, normal)
            + light.sunColour * (shipGlint * shineAt(light, point, normal, eye, shipShininess));
        lit.push_back({clamp01(colour.red), clamp01(colour.green), clamp01(colour.blue)});
    }
    return lit;
}
