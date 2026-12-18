#include "game/defended_world.h"
#include "game/explosion_sound.h"
#include "game/flight.h"
#include "game/meteoroid_field.h"
#include "game/meteoroid_hits.h"
#include "game/space_map.h"
#include "game/world_fall.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;

DefendedWorld moon()
{
    return *moonDefenceMap().world;
}

// A meteoroid just below the foot of the Moon's corridor, going down.
Meteoroid justPast(MeteoroidSize size, unsigned int seed)
{
    const DefenceCorridor corridor = *moonDefenceMap().corridor;
    Meteoroid meteoroid = makeMeteoroid(0, size, seed, corridor.flow * 99.0f);
    meteoroid.velocity = corridor.flow * speedOf(size);
    return meteoroid;
}

void runFor(Flight& flight, float seconds)
{
    const int frames = static_cast<int>(std::lround(seconds / frame));
    for (int i = 0; i < frames; ++i) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
    }
}

} // namespace

TEST_CASE("a fall begins as the meteoroid was going and ends on the face of the world seen from above")
{
    const WorldPlace place = placeOf(moon(), {});
    const Vec3 from{60.0f, -90.0f, 10.0f};
    const Vec3 ways[] = {{0.5f, -0.8f, 0.0f}, {0.0f, -0.3f, 1.0f}, {1.0f, 0.2f, 0.0f},
        {0.0f, 1.0f, 0.1f}, {-0.7f, -0.7f, 0.2f}};
    for (const Vec3& way : ways) {
        for (unsigned int seed = 0; seed < 200; ++seed) {
            const Vec3 velocity = normalized(way) * 10.0f;
            const WorldFall fall = startFall(from, velocity, place, seed);
            REQUIRE(length(fallPosition(fall, 0.0f) - from) < 1e-3f);
            REQUIRE(length(fallVelocity(fall, 0.0f) - velocity) < 1e-3f);

            const Vec3 end = fallPosition(fall, world_fall::fallSeconds);
            REQUIRE(length(end - fall.ground) < 0.1f);
            REQUIRE_THAT(length(end - place.centre), WithinAbs(place.radius, 5.0));
            // On the near side, where it can be seen.
            REQUIRE(dot(normalized(end - place.centre), normalized(from - place.centre)) > 0.75f);
            // And never through the ground before.
            for (float t = 0.5f; t < world_fall::fallSeconds - 0.2f; t += 0.5f) {
                REQUIRE(length(fallPosition(fall, t) - place.centre) > place.radius);
            }
        }
    }
}

TEST_CASE("it falls faster and faster, and they do not all fall on the same spot")
{
    const WorldPlace place = placeOf(moon(), {});
    const Vec3 flow = moonDefenceMap().corridor->flow;
    const WorldFall fall = startFall(flow * 100.0f, flow * 8.0f, place, 3);
    float before = 0.0f;
    for (float t = 0.0f; t < world_fall::fallSeconds; t += 0.25f) {
        const float speed = length(fallVelocity(fall, t));
        REQUIRE(speed > before - 1e-3f);
        before = speed;
    }
    const WorldFall other = startFall(flow * 100.0f, flow * 8.0f, place, 4);
    REQUIRE(length(fall.ground - other.ground) > 20.0f);
}

TEST_CASE("fire catches behind it a little after the fall has begun")
{
    const WorldPlace place = placeOf(moon(), {});
    WorldFall fall = startFall({0.0f, -100.0f, 0.0f}, {0.0f, -8.0f, 0.0f}, place, 1);
    REQUIRE(fireTrail(fall, 6.0f, 1).empty());
    fall.seconds = 6.0f;
    const auto trail = fireTrail(fall, 6.0f, 1);
    REQUIRE(trail.size() == static_cast<std::size_t>(world_fall::trailPuffs));
    const Vec3 head = fallPosition(fall, 6.0f);
    REQUIRE(length(trail.front().at - head) < 1e-3f);
    const Vec3 going = normalized(fallVelocity(fall, 6.0f));
    REQUIRE(dot(trail.back().at - head, going) < -50.0f); // behind it
    REQUIRE(trail.back().heat < trail.front().heat);
    REQUIRE(trail.back().strength < 0.01f);
}

TEST_CASE("a blast flashes, throws sparks above the ground, and is over in time")
{
    WorldImpact impact;
    impact.craterRadius = 50.0f;
    const auto flash = impactFire(impact);
    REQUIRE(flash.size() > static_cast<std::size_t>(world_fall::sparks));
    for (float age = 0.0f; age < world_fall::impactSeconds; age += 0.1f) {
        impact.seconds = age;
        for (const FirePuff& puff : impactFire(impact)) {
            REQUIRE(dot(puff.at - impact.at, impact.up) >= -1e-3f);
            REQUIRE(puff.strength >= 0.0f);
            REQUIRE(puff.strength <= 1.0f);
            REQUIRE(puff.size > 0.0f);
        }
    }
    impact.seconds = world_fall::impactSeconds;
    REQUIRE(impactFire(impact).empty());
}

TEST_CASE("the larger the meteoroid, the larger its crater")
{
    float before = 1000.0f;
    for (int i = 0; i < meteoroidSizeCount; ++i) {
        const float radius = craterRadiusFor(radiusOf(static_cast<MeteoroidSize>(i)));
        REQUIRE(radius < before);
        before = radius;
    }
}

TEST_CASE("a crater is a bowl with a raised rim, and leaves the rest of the ground alone")
{
    const DefendedWorld world = moon();
    WorldGround ground(world, {}, {0.5f, 0.7f, 0.0f});
    const std::vector<WorldSlice> before = makeWorldCap(world, {}, {0.5f, 0.7f, 0.0f});
    const Vec3 centre = ground.place().centre;
    const Vec3 up = normalized(centre * -1.0f);
    const Vec3 out = normalized(up + Vec3{0.06f, 0.0f, 0.02f});
    const WorldCrater crater{centre + out * ground.place().radius, 90.0f};
    const std::vector<int> changed = ground.dig(crater);
    REQUIRE_FALSE(changed.empty());

    float deepest = 0.0f;
    float highest = 0.0f;
    float brighter = 0.0f;
    for (int which = 0; which < defended_world::slices; ++which) {
        const WorldSlice now = ground.slice(which);
        const WorldSlice& then = before[static_cast<std::size_t>(which)];
        const bool said = std::find(changed.begin(), changed.end(), which) != changed.end();
        REQUIRE(now.points.size() == then.points.size());
        for (std::size_t i = 0; i < now.points.size(); ++i) {
            const float moved = length(now.points[i] - centre) - length(then.points[i] - centre);
            const float away = length(then.points[i] - crater.at);
            if (away < 0.25f * crater.radius) {
                REQUIRE(moved < -5.0f);
            }
            // The shade of the next points may change a little further on.
            if (away > (world_crater::dustReach + 0.5f) * crater.radius || !said) {
                REQUIRE(moved == 0.0f);
                REQUIRE(now.colours[i].red == then.colours[i].red);
            }
            deepest = std::min(deepest, moved);
            highest = std::max(highest, moved);
            brighter = std::max(brighter, now.colours[i].red - then.colours[i].red);
        }
    }
    REQUIRE(deepest < -15.0f);
    REQUIRE(highest > 2.0f);
    REQUIRE(brighter > 0.2f);
}

TEST_CASE("craters never open a gap between a slice of the ground and the next")
{
    const DefendedWorld world = moon();
    WorldGround ground(world, {}, {0.5f, 0.7f, 0.0f});
    // All over the middle, across every edge.
    const Vec3 centre = ground.place().centre;
    const Vec3 up = normalized(centre * -1.0f);
    for (int i = 0; i < 12; ++i) {
        const float turn = 0.5236f * static_cast<float>(i);
        const Vec3 out = normalized(up + Vec3{0.04f * std::cos(turn), 0.0f, 0.04f * std::sin(turn)});
        ground.dig({centre + out * ground.place().radius, 60.0f});
    }
    constexpr std::size_t row = defended_world::sectors / defended_world::slices + 1;
    for (int which = 0; which < defended_world::slices; ++which) {
        const WorldSlice one = ground.slice(which);
        const WorldSlice next = ground.slice((which + 1) % defended_world::slices);
        for (std::size_t ring = 0; ring * row < one.points.size(); ++ring) {
            REQUIRE(one.points[ring * row + row - 1] == next.points[ring * row]);
            REQUIRE(one.colours[ring * row + row - 1].red == next.colours[ring * row].red);
        }
    }
}

TEST_CASE("a meteoroid that gets past in the defence of the Moon falls, blows up and leaves a crater")
{
    Flight flight(moonDefenceMap());
    runFor(flight, frame); // the first one is born, far up
    flight.meteoroidFieldForTests().add(justPast(MeteoroidSize::Tiny, 5));
    runFor(flight, 2.0f);
    const auto& all = flight.meteoroids();
    const auto falling = std::find_if(all.begin(), all.end(), [](const Meteoroid& m) { return m.fall.has_value(); });
    REQUIRE(falling != all.end());
    REQUIRE(falling->visibility > 0.99f);
    REQUIRE(flight.meteoroidField().passed() == 1);
    REQUIRE(flight.craters().empty());

    runFor(flight, world_fall::fallSeconds);
    REQUIRE(flight.craters().size() == 1);
    REQUIRE(flight.impacts().size() == 1);
    const WorldPlace place = placeOf(moon(), {});
    REQUIRE_THAT(length(flight.craters()[0].at - place.centre), WithinAbs(place.radius, 5.0));

    // The blast goes, the crater stays; starting over, neither.
    runFor(flight, world_fall::impactSeconds);
    REQUIRE(flight.impacts().empty());
    REQUIRE(flight.craters().size() == 1);
    flight.reset();
    REQUIRE(flight.craters().empty());
}

TEST_CASE("one that is falling can still be hit, and its pieces fall on their own")
{
    MeteoroidField field(4);
    const SpaceMap map = moonDefenceMap();
    field.comeDown(*map.corridor, placeOf(*map.world, {}));
    field.add(justPast(MeteoroidSize::Large, 6));
    for (int i = 0; i < 60 * 3; ++i) {
        field.update(frame, map.defence, Difficulty::Normal, std::nullopt, 200.0f, false);
    }
    REQUIRE(field.meteoroids().size() == 1);
    REQUIRE(field.meteoroids()[0].fall.has_value());

    const std::vector<Meteoroid> pieces = splitOf(field.meteoroids()[0], Difficulty::Normal, 9);
    REQUIRE(pieces.size() == 2);
    field.clear();
    for (const Meteoroid& piece : pieces) {
        REQUIRE_FALSE(piece.fall.has_value());
        field.add(piece);
    }
    int landed = 0;
    for (int i = 0; i < 60 * 12; ++i) {
        field.update(frame, map.defence, Difficulty::Normal, std::nullopt, 200.0f, false);
        landed += static_cast<int>(field.landings().size());
    }
    REQUIRE(landed == 2);
    REQUIRE(field.meteoroids().empty());
}

TEST_CASE("one knocked off its way falls again from there")
{
    MeteoroidField field(4);
    const SpaceMap map = moonDefenceMap();
    field.comeDown(*map.corridor, placeOf(*map.world, {}));
    field.add(justPast(MeteoroidSize::Large, 6));
    for (int i = 0; i < 60 * 2; ++i) {
        field.update(frame, map.defence, Difficulty::Easy, std::nullopt, 200.0f, false);
    }
    const Vec3 at = field.meteoroids()[0].position;
    const Vec3 way = normalized(field.meteoroids()[0].velocity);
    REQUIRE(field.bounceOffSphere(at + way * 8.0f, 4.0f).has_value());
    field.update(frame, map.defence, Difficulty::Easy, std::nullopt, 200.0f, false);
    REQUIRE(field.meteoroids()[0].fall->seconds < 0.1f);
    REQUIRE(dot(field.meteoroids()[0].velocity, way) < 0.0f); // thrown back, for a moment
}

TEST_CASE("without a world below nobody falls")
{
    Flight flight(debugMap());
    for (int i = 0; i < 60 * 90; ++i) {
        flight.update(0.0f, frame, FlightInput{}, Difficulty::Extreme);
        for (const Meteoroid& meteoroid : flight.meteoroids()) {
            REQUIRE_FALSE(meteoroid.fall.has_value());
        }
    }
    REQUIRE(flight.meteoroidField().passed() > 0);
    REQUIRE(flight.craters().empty());
}

TEST_CASE("each impact is heard once, louder for a larger meteoroid but always below one nearby")
{
    Flight flight(moonDefenceMap());
    runFor(flight, frame);
    flight.meteoroidFieldForTests().add(justPast(MeteoroidSize::Small, 5));
    int heard = 0;
    for (int i = 0; i < 60 * 15; ++i) {
        flight.update(frame, frame, FlightInput{}, Difficulty::Easy);
        if (const auto radius = flight.largestLanding()) {
            ++heard;
            REQUIRE(*radius == radiusOf(MeteoroidSize::Small));
        }
    }
    REQUIRE(heard == 1);

    REQUIRE(impactVolume(radiusOf(MeteoroidSize::Tiny)) > 0.1f);
    REQUIRE(impactVolume(radiusOf(MeteoroidSize::Large)) > 2.0f * impactVolume(radiusOf(MeteoroidSize::Tiny)));
    REQUIRE(impactVolume(100.0f) < explosionSound.volume);
}
