#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ship_view_point.h"

#include <cmath>
#include <vector>

using Catch::Matchers::WithinAbs;
using namespace ship_shape;

namespace {

constexpr float degree = 3.14159265f / 180.0f;

// Players looking every which way.
std::vector<FreeCamera> playersLookingAround()
{
    std::vector<FreeCamera> players;
    for (float right : {0.0f, 300.0f, -700.0f}) {
        for (float up : {0.0f, 150.0f, -250.0f}) {
            FreeCamera player;
            CameraInput input;
            input.lookRight = right;
            input.lookUp = up;
            player.update(input, 0.0f);
            input = CameraInput{};
            input.forward = 1.0f;
            player.update(input, 0.7f);
            players.push_back(player);
        }
    }
    return players;
}

// How far below the middle of the view a point is, as an angle, and
// whether it is ahead of the eye at all.
float angleBelowMiddle(const ViewPoint& view, Vec3 point)
{
    const Vec3 toPoint = point - view.eye;
    return std::atan2(-dot(toPoint, view.up), dot(toPoint, view.forward));
}

} // namespace

TEST_CASE("the ship is where the player is and points where the player looks")
{
    for (const FreeCamera& player : playersLookingAround()) {
        const ShipPose pose = shipPoseOf(player);
        REQUIRE(pose.position == player.position());
        REQUIRE_THAT(dot(pose.forward, player.forward()), WithinAbs(1.0, 1e-5));
        REQUIRE_THAT(dot(pose.up, pose.forward), WithinAbs(0.0, 1e-5));
        REQUIRE_THAT(length(pose.up), WithinAbs(1.0, 1e-5));
        // Level from side to side: its right stays level.
        REQUIRE_THAT(pose.right().y, WithinAbs(0.0, 1e-5));
        REQUIRE(pose.up.y > 0.0f);
    }
}

TEST_CASE("the eye sits always at the same place on the ship: above and behind its top")
{
    for (const FreeCamera& player : playersLookingAround()) {
        const ShipPose pose = shipPoseOf(player);
        const ViewPoint view = viewPointOf(pose);
        const Vec3 offset = view.eye - pose.position;
        REQUIRE_THAT(dot(offset, pose.up), WithinAbs(ship_view::eyeHeight, 1e-4));
        REQUIRE_THAT(dot(offset, pose.forward), WithinAbs(-ship_view::eyeBehind, 1e-4));
        REQUIRE_THAT(dot(offset, pose.right()), WithinAbs(0.0, 1e-4));
        REQUIRE(ship_view::eyeHeight > halfHeight); // above the top corner
        REQUIRE(view.forward == pose.forward);
        REQUIRE(view.up == pose.up);
    }
}

TEST_CASE("from the eye, the tip and both guns are in sight, ahead and below the middle")
{
    const ShipModel ship = makeShipModel();
    const float halfView = ship_view::verticalFieldOfViewDegrees / 2.0f * degree;
    for (const FreeCamera& player : playersLookingAround()) {
        const ShipPose pose = shipPoseOf(player);
        const ViewPoint view = viewPointOf(pose);

        std::vector<Vec3> mustSee{pose.toScene({0.0f, 0.0f, -bodyLength})};
        for (const ShipGun& gun : ship.guns) {
            mustSee.push_back(pose.toScene(gun.muzzle));
        }
        for (const Vec3& point : mustSee) {
            REQUIRE(dot(point - view.eye, view.forward) > 0.0f); // ahead
            const float below = angleBelowMiddle(view, point);
            REQUIRE(below > 0.0f);
            REQUIRE(below < halfView);
        }
    }
}
