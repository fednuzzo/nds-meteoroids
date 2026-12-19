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

TEST_CASE("the ship fires three shots a second at most, even with a pair still flying")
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

TEST_CASE("each laser flies four times the sphere's radius, then vanishes")
{
    const float range = laser_shot::rangeInRadii * bounds.radius;
    Lasers lasers = firedFromCentre();
    const Vec3 start = lasers.inFlight()[0].head;
    const float step = 1.0f / 60.0f;
    float farthest = 0.0f;
    int frames = 0;
    while (!lasers.inFlight().empty() && frames < 600) {
        farthest = length(lasers.inFlight()[0].head - start);
        lasers.update(step, bounds);
        ++frames;
    }
    REQUIRE(lasers.inFlight().empty());
    // It went past the edge of the sphere, and about 200 units in all.
    REQUIRE(farthest > range - laser_shot::speed * step - 0.01f);
    REQUIRE(farthest < range + 1e-3f);
    // As long as its range takes at its speed: two seconds.
    const float flownFor = static_cast<float>(frames) * step;
    REQUIRE_THAT(flownFor, WithinAbs(range / laser_shot::speed, 2.0f * step));
}

TEST_CASE("fired outwards from near the edge, a laser still flies its whole range")
{
    ShipPose nearEdge;
    nearEdge.position = {0.0f, 0.0f, -49.5f};
    nearEdge.forward = {0.0f, 0.0f, -1.0f}; // towards the edge
    Lasers lasers;
    lasers.fire(ship, nearEdge, aimPoint(ship, nearEdge));
    const float wholeFlight = laser_shot::rangeInRadii * bounds.radius / laser_shot::speed;
    lasers.update(0.8f * wholeFlight, bounds); // 160 units: well out of the sphere
    REQUIRE(lasers.inFlight().size() == 2);
    REQUIRE(length(lasers.inFlight()[0].tail() - bounds.centre) > bounds.radius);
    lasers.update(0.3f * wholeFlight, bounds); // past its 200 units
    REQUIRE(lasers.inFlight().empty());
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

TEST_CASE("a laser remembers where its head was before each move, so all it swept is known")
{
    Lasers lasers = firedFromCentre();
    for (const Laser& laser : lasers.inFlight()) {
        REQUIRE(laser.previousHead == laser.head); // so far it swept only itself
        REQUIRE(length(laser.sweptFrom() - laser.tail()) < 1e-5f);
    }
    const Vec3 headBefore = lasers.inFlight()[0].head;
    lasers.update(0.1f, bounds);
    const Laser& moved = lasers.inFlight()[0];
    REQUIRE(moved.previousHead == headBefore);
    // From its tail before the move to its head after it.
    REQUIRE_THAT(length(moved.head - moved.sweptFrom()),
        WithinAbs(laser_shot::length + laser_shot::speed * 0.1f, 1e-3));
}

TEST_CASE("lasers that have hit something are taken away, and the others keep flying in order")
{
    Lasers lasers = firedFromCentre();
    lasers.update(laser_shot::secondsBetweenShots, bounds);
    lasers.fire(ship, atCentre, aimPoint(ship, atCentre));
    REQUIRE(lasers.inFlight().size() == 4);
    const Laser second = lasers.inFlight()[1];
    const Laser fourth = lasers.inFlight()[3];

    lasers.removeAt({2, 0, 2}); // in any order, even twice
    REQUIRE(lasers.inFlight().size() == 2);
    REQUIRE(lasers.inFlight()[0].head == second.head);
    REQUIRE(lasers.inFlight()[1].head == fourth.head);

    lasers.removeAt({7}); // nothing there: nothing happens
    REQUIRE(lasers.inFlight().size() == 2);
}
