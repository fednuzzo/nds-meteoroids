#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/aim.h"
#include "game/alien_target.h"

#include <map>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

const ShipModel ship = makeShipModel();
const ShipPose atCentre{};

// A pair of lasers fired from the centre towards the reticle.
Lasers firedFromCentre()
{
    Lasers lasers;
    lasers.fire(ship, atCentre, aimPoint(ship, atCentre));
    return lasers;
}

// A point `distance` ahead along the first laser's way.
Vec3 onTheWay(const Lasers& lasers, float distance)
{
    const Laser& laser = lasers.inFlight().front();
    return laser.head + laser.direction * distance;
}

// Moves the lasers on until they have flown past `distance`.
void flyPast(Lasers& lasers, AlienCourse& course, float distance, int* hits = nullptr)
{
    const float frame = 1.0f / 60.0f;
    for (float flown = 0.0f; flown < distance + 5.0f; flown += laser_shot::speed * frame) {
        lasers.update(frame, BoundsSphere{});
        const bool hit = course.update(frame, lasers);
        if (hits != nullptr && hit) {
            ++*hits;
        }
    }
}

} // namespace

TEST_CASE("the alien is our own pixel monster, 11 by 8, the same on its left and right")
{
    using namespace alien_target;
    REQUIRE(figure.size() == rows);
    int pixels = 0;
    for (int row = 0; row < rows; ++row) {
        REQUIRE(figure[static_cast<std::size_t>(row)].size() == columns);
        for (int column = 0; column < columns; ++column) {
            REQUIRE(alienPixel(row, column) == alienPixel(row, columns - 1 - column));
            pixels += alienPixel(row, column) ? 1 : 0;
        }
    }
    REQUIRE(pixels > 40);
    REQUIRE_FALSE(alienPixel(-1, 5));
    REQUIRE_FALSE(alienPixel(0, columns));
    // About as big as a buoy, a little bigger.
    REQUIRE_THAT(columns * pixel, WithinAbs(4.4f, 1e-4));
    REQUIRE_THAT(rows * pixel, WithinAbs(3.2f, 1e-4));
}

TEST_CASE("the outline runs only between a pixel and an empty place, and closes on itself")
{
    const auto outline = alienOutline();
    REQUIRE_FALSE(outline.empty());
    std::map<std::pair<int, int>, int> meetings;
    for (const auto& [from, to] : outline) {
        // One step, across or up and down.
        REQUIRE(std::abs(from.row - to.row) + std::abs(from.column - to.column) == 1);
        // A pixel on one side, nothing on the other.
        int insideA = 0;
        int insideB = 0;
        if (from.row == to.row) {
            const int column = std::min(from.column, to.column);
            insideA = alienPixel(from.row - 1, column);
            insideB = alienPixel(from.row, column);
        } else {
            const int row = std::min(from.row, to.row);
            insideA = alienPixel(row, from.column - 1);
            insideB = alienPixel(row, from.column);
        }
        REQUIRE(insideA != insideB);
        ++meetings[{from.row, from.column}];
        ++meetings[{to.row, to.column}];
    }
    // Every corner of the outline is met by an even number of its steps:
    // it has no loose ends.
    for (const auto& [corner, count] : meetings) {
        REQUIRE(count % 2 == 0);
    }
}

TEST_CASE("the alien's wireframe is its outline front and back, joined at the corners, round its place")
{
    const AlienTarget alien{{10.0f, 0.0f, -20.0f}};
    const auto edges = alienEdges(alien);
    REQUIRE(edges.size() > 2 * alienOutline().size());
    for (const auto& [from, to] : edges) {
        REQUIRE(length(from - alien.position) < 3.0f);
        REQUIRE(length(to - alien.position) < 3.0f);
    }
    // The joining lines run front to back, as long as the alien is thick.
    const auto& join = edges.back();
    REQUIRE_THAT(length(join.second - join.first), WithinAbs(alien_target::depth, 1e-4));
}

TEST_CASE("the alien turns on itself round the vertical")
{
    AlienTarget alien;
    AlienTarget turned = alien;
    turned.spin = std::numbers::pi_v<float> / 2.0f;
    const auto [from, to] = alienEdges(alien).front();
    const auto [turnedFrom, turnedTo] = alienEdges(turned).front();
    REQUIRE_THAT(turnedFrom.y, WithinAbs(from.y, 1e-5));
    REQUIRE_THAT(length(turnedFrom), WithinAbs(length(from), 1e-4));
    REQUIRE_FALSE(turnedFrom.x == from.x);

    AlienCourse course({{0.0f, 0.0f, -20.0f}});
    Lasers none;
    course.update(1.0f, none);
    REQUIRE_THAT(course.next()->spin, WithinAbs(std::numbers::pi_v<float> / 4.0f, 1e-4));
}

TEST_CASE("a laser hits an alien when it passes near its middle, even with a long step")
{
    const Lasers lasers = firedFromCentre();
    const Laser& laser = lasers.inFlight().front();
    AlienTarget alien{laser.head};
    REQUIRE(laserHitsAlien(laser, alien));
    alien.position = laser.head + Vec3{alien_target::hitRadius + 0.5f, 0.0f, 0.0f};
    REQUIRE_FALSE(laserHitsAlien(laser, alien));

    // A step that sweeps right across the alien still hits it.
    Laser fast = laser;
    fast.previousHead = laser.head - laser.direction * 10.0f;
    alien.position = laser.head - laser.direction * 7.0f;
    REQUIRE(laserHitsAlien(fast, alien));
}

TEST_CASE("the aliens are hit in order: only the next counts, the laser vanishes, and the next shows")
{
    Lasers lasers = firedFromCentre();
    // The second alien stands in the way, the first stands aside.
    const Vec3 inTheWay = onTheWay(lasers, 20.0f);
    AlienCourse course({inTheWay + Vec3{0.0f, 20.0f, 0.0f}, inTheWay});
    REQUIRE(course.shown().size() == 1);
    int hits = 0;
    flyPast(lasers, course, 20.0f, &hits);
    REQUIRE(hits == 0);
    REQUIRE(course.hitCount() == 0);

    // Now the first in the way: hit, the laser that hit it is gone.
    lasers = firedFromCentre();
    const Vec3 ahead = onTheWay(lasers, 20.0f);
    course = AlienCourse({ahead, ahead + Vec3{0.0f, 20.0f, 0.0f}});
    const std::size_t flying = lasers.inFlight().size();
    hits = 0;
    for (int i = 0; i < 60 && course.hitCount() == 0; ++i) {
        lasers.update(1.0f / 60.0f, BoundsSphere{});
        hits += course.update(1.0f / 60.0f, lasers) ? 1 : 0;
    }
    REQUIRE(hits == 1);
    REQUIRE(course.hitCount() == 1);
    REQUIRE(lasers.inFlight().size() == flying - 1);
    REQUIRE(course.shown().size() == 2);
    REQUIRE(course.shown()[0].hit);
    REQUIRE_FALSE(course.shown()[1].hit);
    REQUIRE(course.next()->position == ahead + Vec3{0.0f, 20.0f, 0.0f});

    course.reset();
    REQUIRE(course.hitCount() == 0);
    REQUIRE(course.shown().size() == 1);
    REQUIRE_FALSE(course.shown()[0].hit);
    REQUIRE(course.size() == 2);
}
