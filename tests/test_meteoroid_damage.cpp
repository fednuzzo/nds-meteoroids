#include "game/explosion_sound.h"
#include "game/flight.h"
#include "game/meteoroid_damage.h"
#include "game/meteoroid_field.h"
#include "game/meteoroid_hits.h"
#include "game/score.h"
#include "game/ship_motion.h"
#include "game/space_map.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <random>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;
const BoundsSphere bounds;

Meteoroid still(MeteoroidSize size, Vec3 at)
{
    Meteoroid meteoroid = makeMeteoroid(0, size, 12, at);
    meteoroid.velocity = {0.0f, 0.0f, 0.001f};
    return meteoroid;
}

// Fires pairs of lasers at what is straight ahead until something breaks, or
// `most` pairs are gone. Says how many it took, or 0.
int pairsToBreak(MeteoroidField& field, Difficulty difficulty, int most = 20)
{
    Lasers lasers;
    const ShipModel ship = makeShipModel();
    for (int pair = 1; pair <= most; ++pair) {
        REQUIRE(lasers.fire(ship, ShipPose{}, {0.0f, 0.0f, -60.0f}));
        for (int i = 0; i < 60; ++i) {
            lasers.update(frame, bounds);
            if (!field.hitWith(lasers, difficulty).empty()) {
                return pair;
            }
        }
    }
    return 0;
}

int countOf(const MeteoroidField& field, MeteoroidSize size)
{
    const auto& all = field.meteoroids();
    return static_cast<int>(std::count_if(
        all.begin(), all.end(), [size](const Meteoroid& m) { return m.size == size; }));
}

} // namespace

TEST_CASE("a huge one breaks at the fourth pair of lasers, a colossal one at the tenth, at any level")
{
    for (Difficulty difficulty :
        {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard, Difficulty::Extreme}) {
        MeteoroidField huge;
        huge.add(still(MeteoroidSize::Huge, {0.0f, 0.0f, -60.0f}));
        REQUIRE(pairsToBreak(huge, difficulty) == 4);
        REQUIRE(huge.destroyed() == 1);
        REQUIRE(countOf(huge, MeteoroidSize::Large) == 2);

        MeteoroidField colossal;
        colossal.add(still(MeteoroidSize::Colossal, {0.0f, 0.0f, -60.0f}));
        REQUIRE(pairsToBreak(colossal, difficulty) == 10);
        REQUIRE(countOf(colossal, MeteoroidSize::Huge) == 2);
        REQUIRE(colossal.bursts().size() == 1);
        for (const Meteoroid& piece : colossal.meteoroids()) {
            REQUIRE(piece.strikes.empty()); // whole again
        }
    }
}

TEST_CASE("the sizes there were before still break at the first hit, and split as the level says")
{
    for (MeteoroidSize size : {MeteoroidSize::Large, MeteoroidSize::Medium, MeteoroidSize::Normal,
             MeteoroidSize::Small, MeteoroidSize::Tiny}) {
        REQUIRE(hitsToBreak(size) == 1);
        REQUIRE_FALSE(isHard(size));
    }
    REQUIRE(breaksApart(MeteoroidSize::Large, Difficulty::Easy));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Medium, Difficulty::Easy));
    REQUIRE(breaksApart(MeteoroidSize::Small, Difficulty::Extreme));
    REQUIRE_FALSE(breaksApart(MeteoroidSize::Tiny, Difficulty::Extreme));
}

TEST_CASE("the two lasers of a pair count once, even if they arrive apart")
{
    Meteoroid colossal = still(MeteoroidSize::Colossal, {0.0f, 0.0f, -60.0f});
    REQUIRE(takeHit(colossal, 7, {0.0f, 0.0f, -42.0f}));
    REQUIRE_FALSE(takeHit(colossal, 7, {1.0f, 0.0f, -42.0f}));
    REQUIRE(takeHit(colossal, 8, {0.0f, 0.0f, -42.0f}));
    REQUIRE_THAT(damageOf(colossal), WithinAbs(0.2, 1e-5));
}

TEST_CASE("a hit that does not break is told apart from one that does")
{
    MeteoroidField field;
    field.add(still(MeteoroidSize::Huge, {0.0f, 0.0f, -30.0f}));
    Lasers lasers;
    lasers.fire(makeShipModel(), ShipPose{}, {0.0f, 0.0f, -30.0f});
    int dents = 0;
    for (int i = 0; i < 60; ++i) {
        lasers.update(frame, bounds);
        REQUIRE(field.hitWith(lasers, Difficulty::Easy).empty());
        dents += field.dents();
    }
    REQUIRE(dents == 1);
    REQUIRE(field.destroyed() == 0);
    REQUIRE(lasers.inFlight().empty()); // they stopped there
    REQUIRE(explosion_sound::dentVolume < explosionSound.volume);
}

TEST_CASE("a laser strikes the side of the rock it comes from")
{
    const Meteoroid rock = still(MeteoroidSize::Huge, {0.0f, 0.0f, -50.0f});
    const Vec3 at = strikePoint(rock, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f});
    REQUIRE_THAT(at.z, WithinAbs(-30.0, 1e-3));
}

TEST_CASE("the rock lights up where it is hit, and cracks open further as the harm grows")
{
    Meteoroid colossal = still(MeteoroidSize::Colossal, {0.0f, 0.0f, -60.0f});
    const MeteoroidShape shape = makeMeteoroidShape(colossal.size, colossal.seed);
    const std::vector<float> cracks = cracksOf(shape, colossal.seed);
    REQUIRE(cracks.size() == shape.points.size());
    const auto cracked = std::count_if(cracks.begin(), cracks.end(), [](float c) { return c > 0.5f; });
    const double share = static_cast<double>(cracked) / static_cast<double>(cracks.size());
    REQUIRE(share > 0.02); // a thin net, neither nothing nor everything
    REQUIRE(share < 0.30);

    auto lit = [&] {
        int count = 0;
        for (const Rgb& light : damageGlow(shape, cracks, colossal)) {
            count += light.red > 0.1f ? 1 : 0;
        }
        return count;
    };
    REQUIRE(lit() == 0);

    REQUIRE(takeHit(colossal, 1, {0.0f, 0.0f, -42.0f}));
    const Vec3 struck = colossal.strikes[0].at;
    const std::vector<Rgb> glow = damageGlow(shape, cracks, colossal);
    for (std::size_t i = 0; i < glow.size(); ++i) {
        const float away = length(normalized(shape.points[i]) - struck);
        if (away < 0.08f) {
            REQUIRE(glow[i].red > 0.5f);
        } else if (away > 1.0f) {
            REQUIRE(glow[i].red < 0.001f);
        }
    }

    // The flash goes, the cracks stay; more hits, more cracks.
    colossal.strikes[0].seconds = 10.0f;
    const int afterOne = lit();
    REQUIRE(afterOne > 0);
    for (int shot = 2; shot <= 9; ++shot) {
        takeHit(colossal, shot, {0.0f, 0.0f, -42.0f});
        colossal.strikes.back().seconds = 10.0f;
    }
    REQUIRE(lit() > 3 * afterOne);
}

TEST_CASE("down the corridor one in six is huge, and now and then one is colossal, never two at once")
{
    const SpaceMap map = moonDefenceMap();
    MeteoroidField field(9);
    field.comeDown(*map.corridor);
    for (int i = 0; i < 180; ++i) {
        field.spawn(map.defence);
        REQUIRE(countOf(field, MeteoroidSize::Colossal) <= 1);
    }
    REQUIRE(countOf(field, MeteoroidSize::Colossal) == 1);
    // One in six, and those that came in place of a second colossal one.
    REQUIRE(countOf(field, MeteoroidSize::Huge) == 30 + 9);
    REQUIRE(countOf(field, MeteoroidSize::Large) == 180 - 40);
}

TEST_CASE("where there is no world to defend no hard one ever comes")
{
    Flight flight(debugMap());
    for (int i = 0; i < 60 * 120; ++i) {
        flight.update(0.0f, frame, FlightInput{}, Difficulty::Extreme);
        for (const Meteoroid& meteoroid : flight.meteoroids()) {
            REQUIRE_FALSE(isHard(meteoroid.size));
        }
    }
}

TEST_CASE("the hard ones score when they break")
{
    REQUIRE(pointsFor(MeteoroidSize::Colossal) == 500);
    REQUIRE(pointsFor(MeteoroidSize::Huge) == 200);
    REQUIRE(pointsFor(MeteoroidSize::Large) == 50);
    REQUIRE(pointsFor(MeteoroidSize::Tiny) == 250);
}

TEST_CASE("a hard one does not budge on the shield: the ship is thrown off, unharmed")
{
    Flight flight(moonDefenceMap());
    flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
    const Vec3 start = flight.shipPose().position;
    Meteoroid colossal = still(MeteoroidSize::Colossal, start + Vec3{0.0f, 0.0f, -43.0f});
    colossal.velocity = {0.0f, 0.0f, speedOf(MeteoroidSize::Colossal)};
    flight.meteoroidFieldForTests().add(colossal);
    for (int i = 0; i < 60 * 2; ++i) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
        REQUIRE(flight.shipLife().alive());
    }
    REQUIRE_FALSE(flight.shield().charged()); // it was spent
    REQUIRE(flight.shipPose().position.z > start.z + 6.0f);
    const auto& all = flight.meteoroids();
    const auto now = std::find_if(all.begin(), all.end(),
        [](const Meteoroid& m) { return m.size == MeteoroidSize::Colossal; });
    REQUIRE(now != all.end());
    REQUIRE_THAT(now->velocity.z, WithinAbs(speedOf(MeteoroidSize::Colossal), 1e-3));
}

TEST_CASE("the others slide round a colossal one and go on down, rather than back up")
{
    const SpaceMap map = moonDefenceMap();
    const Vec3 flow = map.corridor->flow;
    const Vec3 aside = normalized(cross(flow, Vec3{0.0f, 0.0f, 1.0f}));
    for (float offset : {0.0f, 12.0f, 35.0f}) {
        MeteoroidField field(2);
        field.comeDown(*map.corridor);
        Meteoroid colossal = still(MeteoroidSize::Colossal, {});
        colossal.velocity = flow * speedOf(MeteoroidSize::Colossal);
        Meteoroid large = still(MeteoroidSize::Large, flow * -60.0f + aside * offset);
        large.velocity = flow * speedOf(MeteoroidSize::Large);
        field.add(colossal);
        field.add(large);
        for (int i = 0; i < 60 * 60 && countOf(field, MeteoroidSize::Large) == 1; ++i) {
            field.update(frame, map.defence, Difficulty::Easy, std::nullopt, 200.0f, false);
            for (const Meteoroid& m : field.meteoroids()) {
                if (m.size == MeteoroidSize::Colossal) { // not moved at all
                    REQUIRE(length(m.velocity - flow * speedOf(m.size)) < 1e-3f);
                }
            }
        }
        // Without a world below, what has gone by flies away: both went down.
        REQUIRE(field.passed() >= 1);
        for (const Meteoroid& m : field.meteoroids()) {
            REQUIRE(dot(m.velocity, flow) > 0.0f);
        }
    }
}

TEST_CASE("a destroyed ship comes back along the corridor while a colossal one fills the centre")
{
    Flight flight(moonDefenceMap());
    const Vec3 flow = flight.map().corridor->flow;
    flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
    flight.meteoroidFieldForTests().clear();
    // It runs the ship over twice: the first time the shield is spent.
    Meteoroid colossal = still(MeteoroidSize::Colossal, flow * -44.0f);
    colossal.velocity = flow * speedOf(MeteoroidSize::Colossal);
    flight.meteoroidFieldForTests().add(colossal);
    int gone = 0;
    for (int i = 0; i < 60 * 40 && flight.shipLife().destroyed() < 1; ++i) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
    }
    REQUIRE(flight.shipLife().destroyed() == 1);
    while (!flight.shipLife().alive() && gone < 60 * 60) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
        ++gone;
    }
    REQUIRE(gone < 60 * 5); // soon, not once it has gone by
    const Vec3 back = flight.camera().position();
    REQUIRE(flight.shipInsideDefence());
    REQUIRE(flight.meteoroidField().clearAround(back, ship_life::clearRadius - 1.0f));
}

TEST_CASE("the hard ones fit in the corridor")
{
    const DefenceCorridor corridor = *moonDefenceMap().corridor;
    std::mt19937 random(3);
    for (int i = 0; i < 500; ++i) {
        const float radius = radiusOf(MeteoroidSize::Colossal);
        const CorridorPath path = pathDown(corridor, random, 240.0f, radius);
        const Vec3 middle = path.start + path.direction * 240.0f;
        REQUIRE(length(middle - corridor.centre) <= corridor.radius - radius + 0.01f);
    }
}

TEST_CASE("a knock throws the ship off and dies away in a moment")
{
    ShipMotion motion;
    motion.knock({0.0f, 20.0f, 0.0f});
    REQUIRE(motion.velocity().y == 20.0f);
    for (int i = 0; i < 60 * 3; ++i) {
        motion.update({}, frame);
    }
    REQUIRE(length(motion.velocity()) < 0.1f);

    motion.knock({5.0f, 20.0f, 0.0f});
    motion.stopGoingAlong({0.0f, 1.0f, 0.0f}); // against the edge
    REQUIRE(motion.velocity().y == 0.0f);
    REQUIRE(motion.velocity().x == 5.0f);
    motion.reset();
    REQUIRE(length(motion.velocity()) == 0.0f);
}

TEST_CASE("a hard one that breaks bursts into fire and splinters, gone in a moment")
{
    MeteoroidBurst burst;
    burst.radius = 18.0f;
    REQUIRE(burstFire(burst).size() > static_cast<std::size_t>(meteoroid_damage::splinters));
    auto farthest = [&] {
        float most = 0.0f;
        for (const FirePuff& puff : burstFire(burst)) {
            most = std::max(most, length(puff.at - burst.at));
            REQUIRE(puff.strength >= 0.0f);
            REQUIRE(puff.strength <= 1.0f);
        }
        return most;
    };
    const float atFirst = farthest();
    burst.seconds = 1.0f;
    REQUIRE(farthest() > atFirst + 10.0f);
    burst.seconds = meteoroid_damage::burstSeconds;
    REQUIRE(burstFire(burst).empty());
}
