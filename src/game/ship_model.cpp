#include "ship_model.h"

#include "nds88.h"

#include <algorithm>
#include <utility>

ShipModel makeShipModel()
{
    KitMesh mesh = makeNds88();
    ShipModel model;
    model.points = std::move(mesh.points);
    model.normals = std::move(mesh.normals);
    model.colours = std::move(mesh.colours);
    model.glows = std::move(mesh.glows);
    auto index = [](int i) { return static_cast<unsigned short>(i); };
    for (const auto& [a, b, c] : mesh.triangles) {
        model.triangles.push_back({index(a), index(b), index(c)});
    }

    constexpr float barrel = 0.6f;
    for (std::size_t side = 0; side < 2; ++side) {
        Vec3 muzzle = nds88::gunMuzzle;
        muzzle.x = side == 0 ? -muzzle.x : muzzle.x;
        model.guns[side] = {muzzle + Vec3{0.0f, 0.0f, barrel}, muzzle};
    }

    const KitMesh outline = makeNds88Outline();
    auto point = [&outline](int i) { return outline.points[static_cast<std::size_t>(i)]; };
    for (const auto& [a, b, c] : outline.triangles) {
        model.outline.push_back({point(a), point(b), point(c)});
    }
    return model;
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
            + light.sunColour * (shipGlint * shineAt(light, point, normal, eye, shipShininess))
            + model.glows[i];
        lit.push_back({clamp01(colour.red), clamp01(colour.green), clamp01(colour.blue)});
    }
    return lit;
}
