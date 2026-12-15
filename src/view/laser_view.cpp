#include "laser_view.h"

#include "game/laser_look.h"
#include "star_glow.h"

#include <cmath>

namespace {

constexpr int rodSides = 8;

Vector3 toRaylib(Vec3 v)
{
    return {v.x, v.y, v.z};
}

Color toColour(Rgb colour, float opacity)
{
    auto level = [](float channel) {
        return static_cast<unsigned char>(255.0f * std::fmin(channel, 1.0f));
    };
    return {level(colour.red), level(colour.green), level(colour.blue), level(opacity)};
}

} // namespace

void drawLasers(const Lasers& lasers, const ShipModel& ship, const ShipPose& pose,
    const Camera3D& camera)
{
    using namespace laser_look;

    // The core: a solid rod, almost white. It takes no light from the sun.
    for (const Laser& laser : lasers.inFlight()) {
        DrawCylinderEx(toRaylib(laser.tail()), toRaylib(laser.head), coreRadius, coreRadius,
            rodSides, toColour(coreColour, 1.0f));
    }

    // Round it, the red edge and the halo add their light to what is behind.
    beginStarGlows();
    for (const Laser& laser : lasers.inFlight()) {
        DrawCylinderEx(toRaylib(laser.tail()), toRaylib(laser.head), edgeRadius, edgeRadius,
            rodSides, toColour(edgeColour, 0.9f));
        for (float along = 0.0f; along <= laser_shot::length; along += glowSpacing) {
            const Vec3 point = laser.tail() + laser.direction * along;
            drawStarGlow3D(camera, toRaylib(point), glowSize, glowTint, glowStrength);
        }
    }

    // The flash at each muzzle, which moves with the ship.
    const float flash = muzzleFlash(lasers.secondsSinceShot());
    if (flash > 0.0f) {
        for (const ShipGun& gun : ship.guns) {
            drawStarGlow3D(camera, toRaylib(pose.toScene(gun.muzzle)), flashSize, glowTint, flash);
        }
    }
    endStarGlows();
}
