#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/aim.h"
#include "game/ship_bank.h"
#include "game/ship_view_point.h"

#include <algorithm>
#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float degree = 3.14159265f / 180.0f;

// The angle between where the eye looks and the aimed point.
float angleFromMiddle(const ViewPoint& view, Vec3 point)
{
    return std::acos(std::clamp(dot(normalized(point - view.eye), view.forward), -1.0f, 1.0f));
}

} // namespace

TEST_CASE("the aimed point lies straight ahead of the guns, at the aiming distance")
{
    const ShipModel ship = makeShipModel();
    ShipPose pose;
    pose.position = {3.0f, -2.0f, 5.0f};
    pose.forward = normalized(Vec3{1.0f, 0.2f, -1.0f});
    pose.up = normalized(cross(cross(pose.forward, Vec3{0.0f, 1.0f, 0.0f}), pose.forward));

    const Vec3 between = pose.toScene((ship.guns[0].muzzle + ship.guns[1].muzzle) * 0.5f);
    const Vec3 aim = aimPoint(ship, pose);
    REQUIRE_THAT(length(aim - between), WithinAbs(aimDistance, 1e-3));
    REQUIRE_THAT(dot(normalized(aim - between), pose.forward), WithinAbs(1.0, 1e-5));
}

TEST_CASE("with the ship level, the reticle sits close to the middle of the view")
{
    const ShipModel ship = makeShipModel();
    for (float right : {0.0f, 400.0f, -900.0f}) {
        for (float up : {0.0f, 200.0f, -300.0f}) {
            FreeCamera player;
            CameraInput input;
            input.lookRight = right;
            input.lookUp = up;
            player.update(input, 0.0f);

            const ShipPose pose = shipPoseOf(player);
            const ViewPoint view = viewPointOf(pose);
            const Vec3 aim = aimPoint(ship, pose);
            REQUIRE(dot(aim - view.eye, view.forward) > 0.0f); // ahead of the eye
            REQUIRE(angleFromMiddle(view, aim) < 1.0f * degree);
        }
    }
}

TEST_CASE("as the ship leans, the reticle moves a little, and stays in view")
{
    const ShipModel ship = makeShipModel();
    const ShipPose level;
    const ViewPoint view = viewPointOf(level);
    const ShipPose leaning = tiltedPose(level, ShipBank::largestRoll, -ShipBank::largestPitch);

    const Vec3 still = aimPoint(ship, level);
    const Vec3 moved = aimPoint(ship, leaning);
    REQUIRE(length(moved - still) > 1.0f);
    REQUIRE(angleFromMiddle(view, moved) < ship_view::verticalFieldOfViewDegrees / 2.0f * degree);
}

TEST_CASE("the lasers pass where the reticle is seen to be, whatever the distance of what it covers")
{
    const ShipModel ship = makeShipModel();
    const ShipPose pose;
    const Vec3 eye = viewPointOf(pose).eye;
    const Vec3 aim = aimPoint(ship, pose);
    const Vec3 way = normalized(aim - eye);
    for (float distance : {20.0f, 60.0f, 150.0f, 190.0f}) {
        // A tiny rock right under the reticle.
        const AimTarget rock{eye + way * distance, 1.4f};
        const Vec3 point = firingPoint(eye, aim, {rock}, 6.0f);
        REQUIRE(length(point - rock.centre) < 1e-3f);
        for (const ShipGun& gun : ship.guns) {
            const Vec3 shot = normalized(point - gun.muzzle);
            const float along = dot(rock.centre - gun.muzzle, shot);
            REQUIRE(length(rock.centre - gun.muzzle - shot * along) < 0.01f);
        }
    }
    // Nothing under it, only beside it or too near: straight ahead as ever.
    REQUIRE(firingPoint(eye, aim, {}, 6.0f) == aim);
    REQUIRE(firingPoint(eye, aim, {{eye + way * 50.0f + Vec3{5.0f, 0.0f, 0.0f}, 1.4f}}, 6.0f) == aim);
    REQUIRE(firingPoint(eye, aim, {{eye + way * 4.0f, 1.4f}}, 6.0f) == aim);
    // Of two, the nearer.
    const Vec3 nearer = firingPoint(
        eye, aim, {{eye + way * 90.0f, 2.0f}, {eye + way * 30.0f, 2.0f}}, 6.0f);
    REQUIRE(length(nearer - (eye + way * 30.0f)) < 1e-3f);
}
