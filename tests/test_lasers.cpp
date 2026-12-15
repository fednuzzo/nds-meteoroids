#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/aim.h"
#include "game/lasers.h"

using Catch::Matchers::WithinAbs;

namespace {

const ShipModel ship = makeShipModel();
const ShipPose atCentre{};
const BoundsSphere bounds{};

Lasers firedFromCentre()
{
    Lasers lasers;
    lasers.fire(ship, atCentre, aimPoint(ship, atCentre));
    return lasers;
}

} // namespace

TEST_CASE("a shot is a pair of lasers, one from the muzzle of each gun")
{
    const Lasers lasers = firedFromCentre();
    REQUIRE(lasers.inFlight().size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        const Vec3 muzzle = atCentre.toScene(ship.guns[i].muzzle);
        REQUIRE(length(lasers.inFlight()[i].tail() - muzzle) < 1e-4f);
    }
}

TEST_CASE("both lasers fly towards the point the reticle marks")
{
    const Vec3 aim = aimPoint(ship, atCentre);
    const Lasers lasers = firedFromCentre();
    for (const Laser& laser : lasers.inFlight()) {
        REQUIRE_THAT(length(laser.direction), WithinAbs(1.0, 1e-5));
        const Vec3 toAim = normalized(aim - laser.head);
        REQUIRE(dot(toAim, laser.direction) > 0.9999f);
    }
}

TEST_CASE("the ship fires two shots a second at most, even with a pair still flying")
{
    Lasers lasers = firedFromCentre();
    const Vec3 aim = aimPoint(ship, atCentre);

    // Too soon: nothing.
    lasers.update(laser_shot::secondsBetweenShots - 0.05f, bounds);
    REQUIRE_FALSE(lasers.canFire());
    REQUIRE_FALSE(lasers.fire(ship, atCentre, aim));
    REQUIRE(lasers.inFlight().size() == 2);

    // Paused, the half second does not pass.
    lasers.update(0.0f, bounds);
    REQUIRE_FALSE(lasers.canFire());

    // Half a second on: a second pair, while the first still flies.
    lasers.update(0.05f, bounds);
    REQUIRE(lasers.canFire());
    REQUIRE(lasers.fire(ship, atCentre, aim));
    REQUIRE(lasers.inFlight().size() == 4);
    REQUIRE_FALSE(lasers.canFire());
}

TEST_CASE("lasers fly straight at their speed, with the scene's time")
{
    Lasers lasers = firedFromCentre();
    const Laser before = lasers.inFlight()[0];
    lasers.update(0.1f, bounds);
    const Laser after = lasers.inFlight()[0];
    REQUIRE_THAT(length(after.head - before.head), WithinAbs(0.1 * laser_shot::speed, 1e-3));
    REQUIRE(dot(normalized(after.head - before.head), before.direction) > 0.9999f);

    lasers.update(0.0f, bounds); // a paused scene
    REQUIRE(lasers.inFlight()[0].head == after.head);
}

TEST_CASE("lasers vanish only once they are wholly out of the sphere")
{
    Lasers lasers = firedFromCentre();
    const float step = 1.0f / 60.0f;
    bool wasOutWhileFlying = false;
    int frames = 0;
    while (!lasers.inFlight().empty() && frames < 600) {
        for (const Laser& laser : lasers.inFlight()) {
            // Still flying: its tail has not left the sphere yet.
            wasOutWhileFlying = wasOutWhileFlying
                || length(laser.tail() - bounds.centre) > bounds.radius + laser_shot::speed * step;
        }
        lasers.update(step, bounds);
        ++frames;
    }
    REQUIRE_FALSE(wasOutWhileFlying);
    REQUIRE(lasers.inFlight().empty());
    // The tail starts at the muzzle, a little ahead of the centre: it
    // leaves the sphere after a little less than 50 / 80 of a second.
    const float flown = static_cast<float>(frames) * step;
    REQUIRE(flown > 0.55f);
    REQUIRE(flown < 0.7f);

}

TEST_CASE("a laser fired inwards from near the edge does not vanish at once")
{
    ShipPose nearEdge;
    nearEdge.position = {0.0f, 0.0f, 49.5f};
    nearEdge.forward = {0.0f, 0.0f, -1.0f}; // towards the centre
    Lasers lasers;
    lasers.fire(ship, nearEdge, aimPoint(ship, nearEdge));
    lasers.update(1.0f / 60.0f, bounds);
    REQUIRE(lasers.inFlight().size() == 2);
}

TEST_CASE("clear takes every laser away")
{
    Lasers lasers = firedFromCentre();
    lasers.clear();
    REQUIRE(lasers.inFlight().empty());
    REQUIRE(lasers.canFire());
}

TEST_CASE("the time since the shot starts at a shot, follows the scene's time, and clear forgets it")
{
    Lasers lasers;
    REQUIRE(lasers.secondsSinceShot() > 1.0f); // never fired: no flash
    lasers.fire(ship, atCentre, aimPoint(ship, atCentre));
    REQUIRE(lasers.secondsSinceShot() == 0.0f);
    lasers.update(0.05f, bounds);
    REQUIRE_THAT(lasers.secondsSinceShot(), WithinAbs(0.05, 1e-6));
    lasers.update(0.0f, bounds); // paused
    REQUIRE_THAT(lasers.secondsSinceShot(), WithinAbs(0.05, 1e-6));
    lasers.clear();
    REQUIRE(lasers.secondsSinceShot() > 1.0f);
}
