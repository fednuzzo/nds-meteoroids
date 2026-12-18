#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/meteoroid_field.h"
#include "game/ship_model.h"

#include <algorithm>
#include <cmath>
#include <optional>

using Catch::Matchers::WithinAbs;

namespace {

const BoundsSphere bounds{};
constexpr float frame = 1.0f / 60.0f;

// The chord a straight path from `start` along `direction` cuts through the
// sphere: zero if it misses.
float chordOf(Vec3 start, Vec3 direction)
{
    const Vec3 toCentre = bounds.centre - start;
    const float along = dot(toCentre, direction);
    const Vec3 closest = start + direction * along;
    const float offset = length(closest - bounds.centre);
    if (offset >= bounds.radius) {
        return 0.0f;
    }
    return 2.0f * std::sqrt(bounds.radius * bounds.radius - offset * offset);
}

// A pair of lasers fired from 30 units away straight at `target`.
Lasers firedAt(Vec3 target)
{
    static const ShipModel ship = makeShipModel();
    ShipPose pose;
    pose.position = target + Vec3{0.0f, 0.0f, 30.0f};
    pose.forward = {0.0f, 0.0f, -1.0f};
    Lasers lasers;
    lasers.fire(ship, pose, target);
    return lasers;
}

// Flies `lasers` on, the meteoroids standing still, until they hit one:
// says how many meteoroids were hit.
int flyUntilHit(MeteoroidField& field, Lasers& lasers, Difficulty difficulty)
{
    for (int i = 0; i < 120 && !lasers.inFlight().empty(); ++i) {
        lasers.update(frame, bounds);
        if (const auto hits = field.hitWith(lasers, difficulty); !hits.empty()) {
            return static_cast<int>(hits.size());
        }
    }
    return 0;
}

const Meteoroid* findById(const MeteoroidField& field, int id)
{
    for (const Meteoroid& meteoroid : field.meteoroids()) {
        if (meteoroid.id == id) {
            return &meteoroid;
        }
    }
    return nullptr;
}

} // namespace

TEST_CASE("a meteoroid is born far outside the sphere, see-through, heading in, on a path never shorter than the radius")
{
    MeteoroidField field(123);
    for (int i = 0; i < 300; ++i) {
        field.spawn(bounds);
    }
    for (const Meteoroid& meteoroid : field.meteoroids()) {
        REQUIRE(meteoroid.size == MeteoroidSize::Large);
        const Vec3 fromCentre = meteoroid.position - bounds.centre;
        REQUIRE_THAT(length(fromCentre), WithinAbs(meteoroid_field::farDistance, 1e-2));
        REQUIRE(meteoroid.visibility == 0.0f);
        REQUIRE(dot(fromCentre, meteoroid.velocity) < 0.0f); // towards the sphere
        const Vec3 direction = normalized(meteoroid.velocity);
        REQUIRE(chordOf(meteoroid.position, direction)
            >= meteoroid_field::shortestChordInRadii * bounds.radius - 1e-3f);
    }
}

TEST_CASE("the smaller a meteoroid, the faster it flies")
{
    REQUIRE(speedOf(MeteoroidSize::Large) == 8.0f);
    REQUIRE(speedOf(MeteoroidSize::Medium) > speedOf(MeteoroidSize::Large));
    REQUIRE(speedOf(MeteoroidSize::Normal) > speedOf(MeteoroidSize::Medium));
    REQUIRE(speedOf(MeteoroidSize::Small) > speedOf(MeteoroidSize::Normal));
    REQUIRE(speedOf(MeteoroidSize::Tiny) > speedOf(MeteoroidSize::Small));

    MeteoroidField field;
    field.spawn(bounds);
    REQUIRE_THAT(length(field.meteoroids()[0].velocity), WithinAbs(8.0, 1e-4));
}

TEST_CASE("a large meteoroid is born at once, then every five seconds, never more than six at a time")
{
    MeteoroidField field;
    field.update(frame, bounds);
    REQUIRE(field.meteoroids().size() == 1);
    field.update(meteoroidSpawnSecondsOf(Difficulty::Easy) - 2.0f * frame, bounds);
    REQUIRE(field.meteoroids().size() == 1);
    field.update(2.0f * frame, bounds);
    REQUIRE(field.meteoroids().size() == 2);

    for (int i = 0; i < 20; ++i) {
        field.update(meteoroidSpawnSecondsOf(Difficulty::Easy) / 4.0f, bounds);
        REQUIRE(field.meteoroids().size() <= static_cast<std::size_t>(mostLargeMeteoroidsOf(Difficulty::Easy)));
    }
}

TEST_CASE("a meteoroid flies straight through the sphere and, out the other side, has got past")
{
    MeteoroidField field;
    field.spawn(bounds);
    const Meteoroid first = field.meteoroids()[0];
    const Vec3 direction = normalized(first.velocity);

    auto findFirst = [&field, &first]() -> const Meteoroid* {
        for (const Meteoroid& meteoroid : field.meteoroids()) {
            if (meteoroid.id == first.id) {
                return &meteoroid;
            }
        }
        return nullptr;
    };

    bool wasInside = false;
    Vec3 last = first.position;
    int frames = 0;
    while (findFirst() != nullptr && frames < 60 * 120) {
        field.update(frame, bounds); // others are born meanwhile: they do not matter here
        if (const Meteoroid* now = findFirst()) {
            REQUIRE(length(normalized(now->position - last) - direction) < 1e-3f);
            wasInside = wasInside || length(now->position - bounds.centre) < bounds.radius;
            last = now->position;
        }
        ++frames;
    }
    REQUIRE(findFirst() == nullptr);
    REQUIRE(wasInside);
    REQUIRE(field.passed() >= 1);
    // It left from the far side, moving away.
    REQUIRE(length(last - bounds.centre) > bounds.radius);
    REQUIRE(dot(last - bounds.centre, direction) > 0.0f);
}

TEST_CASE("with no time, nothing moves and nothing is born")
{
    MeteoroidField field;
    field.update(0.0f, bounds);
    REQUIRE(field.meteoroids().empty());
    field.spawn(bounds);
    const Vec3 before = field.meteoroids()[0].position;
    field.update(0.0f, bounds);
    REQUIRE(field.meteoroids()[0].position == before);
}

TEST_CASE("every meteoroid has its own number and its own rock")
{
    MeteoroidField field;
    field.spawn(bounds);
    field.spawn(bounds);
    REQUIRE(field.meteoroids()[0].id != field.meteoroids()[1].id);
    REQUIRE(field.meteoroids()[0].seed != field.meteoroids()[1].seed);
}

TEST_CASE("clearing the field takes every meteoroid away and the count back to zero")
{
    MeteoroidField field;
    field.spawn(bounds);
    for (int i = 0; i < 60 * 60; ++i) {
        field.update(frame, bounds);
    }
    REQUIRE(field.passed() > 0);
    field.clear();
    REQUIRE(field.meteoroids().empty());
    REQUIRE(field.passed() == 0);
    field.update(frame, bounds);
    REQUIRE(field.meteoroids().size() == 1);
}

TEST_CASE("far away a meteoroid fades in as it comes and out as it goes, smoothly")
{
    using namespace meteoroid_field;
    REQUIRE(visibilityAt(farDistance) == 0.0f);
    REQUIRE(visibilityAt(farDistance + 10.0f) == 0.0f);
    REQUIRE(visibilityAt(farDistance - fadeDistance) == 1.0f);
    REQUIRE(visibilityAt(0.0f) == 1.0f);
    float before = 0.0f;
    for (float distance = farDistance; distance >= farDistance - fadeDistance; distance -= 1.0f) {
        const float now = visibilityAt(distance);
        REQUIRE(now >= before);
        REQUIRE(now - before < 0.06f); // no jumps
        before = now;
    }
}

TEST_CASE("a meteoroid counts as past once, on leaving the sphere, then flies on and fades away far off")
{
    MeteoroidField field;
    field.spawn(bounds);
    const int id = field.meteoroids()[0].id;
    auto find = [&field, id]() -> const Meteoroid* {
        for (const Meteoroid& meteoroid : field.meteoroids()) {
            if (meteoroid.id == id) {
                return &meteoroid;
            }
        }
        return nullptr;
    };

    bool solidOnTheWay = false;
    bool countedWhileStillFlying = false;
    int frames = 0;
    while (find() != nullptr && frames < 60 * 120) {
        field.update(frame, bounds);
        if (const Meteoroid* now = find()) {
            solidOnTheWay = solidOnTheWay || now->visibility == 1.0f;
            if (now->gotPast) {
                countedWhileStillFlying = true;
                const float distance = length(now->position - bounds.centre);
                REQUIRE(distance > bounds.radius);
            }
        }
        ++frames;
    }
    REQUIRE(find() == nullptr);
    REQUIRE(solidOnTheWay);
    REQUIRE(countedWhileStillFlying);
}

TEST_CASE("a laser that hits a meteoroid vanishes, and at Normale a large one gives way to two medium ones")
{
    MeteoroidField field;
    field.spawn(bounds);
    const Meteoroid large = field.meteoroids()[0];
    Lasers lasers = firedAt(large.position);
    REQUIRE(flyUntilHit(field, lasers, Difficulty::Normal) == 1);

    REQUIRE(lasers.inFlight().size() < 2); // the laser that hit is gone
    REQUIRE(findById(field, large.id) == nullptr);
    REQUIRE(field.meteoroids().size() == 2);
    for (const Meteoroid& piece : field.meteoroids()) {
        REQUIRE(piece.size == MeteoroidSize::Medium);
        REQUIRE(piece.id > large.id); // ids are never reused
    }
    REQUIRE(field.meteoroids()[0].id != field.meteoroids()[1].id);
    REQUIRE(field.destroyed() == 1);
}

TEST_CASE("at Facile a medium meteoroid hit simply vanishes")
{
    MeteoroidField field;
    field.spawn(bounds);
    Lasers first = firedAt(field.meteoroids()[0].position);
    REQUIRE(flyUntilHit(field, first, Difficulty::Easy) == 1);
    REQUIRE(field.meteoroids().size() == 2);

    const Meteoroid medium = field.meteoroids()[0];
    Lasers second = firedAt(medium.position);
    REQUIRE(flyUntilHit(field, second, Difficulty::Easy) == 1);
    REQUIRE(findById(field, medium.id) == nullptr);
    REQUIRE(field.meteoroids().size() == 1); // only the other medium one is left
    REQUIRE(field.destroyed() == 2);
}

TEST_CASE("a laser that touches nothing flies on, and clear sets the destroyed back to zero")
{
    MeteoroidField field;
    field.spawn(bounds);
    Lasers lasers = firedAt(field.meteoroids()[0].position + Vec3{30.0f, 0.0f, 0.0f});
    REQUIRE(flyUntilHit(field, lasers, Difficulty::Normal) == 0);
    REQUIRE(field.meteoroids().size() == 1);
    REQUIRE(field.destroyed() == 0);

    Lasers hitting = firedAt(field.meteoroids()[0].position);
    REQUIRE(flyUntilHit(field, hitting, Difficulty::Normal) == 1);
    REQUIRE(field.destroyed() == 1);
    field.clear();
    REQUIRE(field.destroyed() == 0);
}

TEST_CASE("the pieces of a meteoroid that has already got past are not counted again")
{
    MeteoroidField field;
    field.spawn(bounds);
    const int id = field.meteoroids()[0].id;
    for (int i = 0; i < 60 * 120; ++i) {
        field.update(frame, bounds);
        const Meteoroid* meteoroid = findById(field, id);
        REQUIRE(meteoroid != nullptr);
        if (meteoroid->gotPast) {
            break;
        }
    }
    const Meteoroid past = *findById(field, id);
    REQUIRE(past.entered);
    REQUIRE(past.gotPast);
    const int passedBefore = field.passed();

    Lasers lasers = firedAt(past.position);
    REQUIRE(flyUntilHit(field, lasers, Difficulty::Normal) == 1);
    for (const Meteoroid& meteoroid : field.meteoroids()) {
        if (meteoroid.id > past.id && meteoroid.size == MeteoroidSize::Medium) {
            REQUIRE(meteoroid.gotPast);
        }
    }
    field.update(frame, bounds);
    REQUIRE(field.passed() == passedBefore);
}

TEST_CASE("two meteoroids thrown at each other in the field bounce off and fly on whole")
{
    MeteoroidField field;
    Meteoroid a = makeMeteoroid(0, MeteoroidSize::Large, 11, {-15.0f, 0.0f, 0.0f});
    a.velocity = Vec3{1.0f, 0.0f, 0.0f} * speedOf(MeteoroidSize::Large);
    Meteoroid b = makeMeteoroid(0, MeteoroidSize::Large, 12, {15.0f, 0.0f, 0.0f});
    b.velocity = Vec3{-1.0f, 0.0f, 0.0f} * speedOf(MeteoroidSize::Large);
    field.add(a);
    field.add(b);
    const int idA = field.meteoroids()[0].id;
    const int idB = field.meteoroids()[1].id;
    REQUIRE(idA != idB);

    for (int i = 0; i < 3 * 60; ++i) { // three seconds: they meet after about one
        field.update(frame, bounds);
    }
    const Meteoroid* nowA = findById(field, idA);
    const Meteoroid* nowB = findById(field, idB);
    REQUIRE(nowA != nullptr);
    REQUIRE(nowB != nullptr);
    REQUIRE(nowA->size == MeteoroidSize::Large); // whole
    REQUIRE(nowA->velocity.x < 0.0f);            // back the way it came
    REQUIRE(nowB->velocity.x > 0.0f);
    REQUIRE(nowA->position.x < -6.0f);
    REQUIRE(nowB->position.x > 6.0f);
    REQUIRE(field.destroyed() == 0);
}

TEST_CASE("a meteoroid that bounces away before entering the sphere never counts as past")
{
    MeteoroidField field;
    // Both outside the sphere on the same line: the outer one heading in,
    // the inner one heading out, so they meet before either is inside.
    Meteoroid outer = makeMeteoroid(0, MeteoroidSize::Large, 21, {0.0f, 0.0f, 100.0f});
    outer.velocity = Vec3{0.0f, 0.0f, -1.0f} * speedOf(MeteoroidSize::Large);
    Meteoroid inner = makeMeteoroid(0, MeteoroidSize::Large, 22, {0.0f, 0.0f, 80.0f});
    inner.velocity = Vec3{0.0f, 0.0f, 1.0f} * speedOf(MeteoroidSize::Large);
    field.add(outer);
    field.add(inner);
    const int outerId = field.meteoroids()[0].id;
    const int innerId = field.meteoroids()[1].id;

    bool innerGotPast = false;
    int frames = 0;
    while (findById(field, outerId) != nullptr && frames < 60 * 120) {
        field.update(frame, bounds);
        if (const Meteoroid* now = findById(field, outerId)) {
            REQUIRE_FALSE(now->entered);
            REQUIRE_FALSE(now->gotPast);
        }
        if (const Meteoroid* now = findById(field, innerId)) {
            innerGotPast = innerGotPast || now->gotPast;
        }
        ++frames;
    }
    REQUIRE(findById(field, outerId) == nullptr); // faded away far off, never counted
    // The inner one was knocked into the sphere, crossed it and got past.
    for (int i = 0; i < 60 * 60 && !innerGotPast; ++i) {
        field.update(frame, bounds);
        if (const Meteoroid* now = findById(field, innerId)) {
            innerGotPast = now->gotPast;
        }
    }
    REQUIRE(innerGotPast);
}

TEST_CASE("a meteoroid that touches the shield in the field bounces off it, and says where it struck")
{
    MeteoroidField field;
    Meteoroid coming = makeMeteoroid(0, MeteoroidSize::Medium, 31, {0.0f, 0.0f, -30.0f});
    coming.velocity = Vec3{0.0f, 0.0f, 1.0f} * speedOf(MeteoroidSize::Medium);
    field.add(coming);
    const int id = field.meteoroids()[0].id;
    const Vec3 shipAt{0.0f, 0.0f, 0.0f};

    std::optional<MeteoroidField::Knock> struck;
    for (int i = 0; i < 5 * 60 && !struck; ++i) {
        field.update(frame, bounds);
        struck = field.bounceOffSphere(shipAt, 2.5f);
    }
    REQUIRE(struck.has_value());
    REQUIRE_THAT(struck->towards.z, WithinAbs(-1.0, 1e-3)); // from the side it came
    REQUIRE_FALSE(struck->unmoved);
    const Meteoroid* now = findById(field, id);
    REQUIRE(now != nullptr);
    REQUIRE(now->velocity.z < 0.0f); // turned back, whole
    REQUIRE(now->size == MeteoroidSize::Medium);
    REQUIRE_FALSE(field.bounceOffSphere(shipAt, 2.5f).has_value()); // once only
}

TEST_CASE("the space round a point is clear when no meteoroid is near it, counting its size")
{
    MeteoroidField field;
    REQUIRE(field.clearAround({0.0f, 0.0f, 0.0f}, 15.0f));
    field.add(makeMeteoroid(0, MeteoroidSize::Large, 41, {20.0f, 0.0f, 0.0f})); // radius 6: reaches to 14
    REQUIRE_FALSE(field.clearAround({0.0f, 0.0f, 0.0f}, 15.0f));
    REQUIRE(field.clearAround({0.0f, 0.0f, 0.0f}, 13.0f));
}

TEST_CASE("at each level the large meteoroids are born as often as it says, never more than its most")
{
    for (const Difficulty level : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard, Difficulty::Extreme}) {
        MeteoroidField field;
        field.update(frame, bounds, level);
        REQUIRE(field.meteoroids().size() == 1); // the first at once
        field.update(meteoroidSpawnSecondsOf(level) - 2.0f * frame, bounds, level);
        REQUIRE(field.meteoroids().size() == 1);
        field.update(2.0f * frame, bounds, level);
        REQUIRE(field.meteoroids().size() == 2);

        std::size_t most = 0;
        for (int i = 0; i < 200; ++i) {
            field.update(meteoroidSpawnSecondsOf(level) / 2.0f, bounds, level);
            std::size_t large = 0;
            for (const Meteoroid& meteoroid : field.meteoroids()) {
                large += meteoroid.size == MeteoroidSize::Large ? 1 : 0;
            }
            REQUIRE(large <= static_cast<std::size_t>(mostLargeMeteoroidsOf(level)));
            most = std::max(most, large);
        }
        // The first ones get past while new ones are born: the field comes
        // close to its most, without always reaching it.
        REQUIRE(4 * most >= 3 * static_cast<std::size_t>(mostLargeMeteoroidsOf(level)));
    }
}

TEST_CASE("an aimed meteoroid is born far out and heads straight for its target")
{
    MeteoroidField field(77);
    const Vec3 target{12.0f, -5.0f, 20.0f};
    for (int i = 0; i < 50; ++i) {
        field.spawnAimedAt(bounds, target);
    }
    for (const Meteoroid& meteoroid : field.meteoroids()) {
        REQUIRE(meteoroid.aimed);
        REQUIRE_THAT(length(meteoroid.position - bounds.centre), WithinAbs(meteoroid_field::farDistance, 1e-2));
        REQUIRE(meteoroid.visibility == 0.0f);
        REQUIRE_THAT(length(meteoroid.velocity), WithinAbs(speedOf(MeteoroidSize::Large), 1e-4));
        // Its path goes right through the target.
        const Vec3 toTarget = normalized(target - meteoroid.position);
        REQUIRE(length(toTarget - normalized(meteoroid.velocity)) < 1e-4f);
    }
}

TEST_CASE("about one meteoroid in seven heads for the ship, and none when there is no ship")
{
    MeteoroidField field(2024);
    const Vec3 ship{0.0f, 0.0f, 0.0f};
    int born = 0;
    int aimed = 0;
    for (int i = 0; i < 2000; ++i) {
        field.update(meteoroidSpawnSecondsOf(Difficulty::Extreme), bounds, Difficulty::Extreme, ship);
        const Meteoroid& newest = field.meteoroids().back();
        ++born;
        aimed += newest.aimed ? 1 : 0;
        field.clear(); // room for the next, at once
    }
    const float share = static_cast<float>(aimed) / static_cast<float>(born);
    REQUIRE(share > 0.10f);
    REQUIRE(share < 0.20f);

    MeteoroidField noShip(2024);
    for (int i = 0; i < 300; ++i) {
        noShip.update(meteoroidSpawnSecondsOf(Difficulty::Extreme), bounds, Difficulty::Extreme);
        REQUIRE_FALSE(noShip.meteoroids().back().aimed);
        noShip.clear();
    }
}

TEST_CASE("more meteoroids head for the ship the farther it strays from the defence sphere")
{
    using namespace meteoroid_field;
    REQUIRE_THAT(aimedShareAt(0.0f, 50.0f, 200.0f), WithinAbs(aimedShare, 1e-6));
    REQUIRE_THAT(aimedShareAt(50.0f, 50.0f, 200.0f), WithinAbs(aimedShare, 1e-6));
    REQUIRE_THAT(aimedShareAt(125.0f, 50.0f, 200.0f),
        WithinAbs((aimedShare + farAimedShare) / 2.0f, 1e-6));
    REQUIRE_THAT(aimedShareAt(200.0f, 50.0f, 200.0f), WithinAbs(farAimedShare, 1e-6));
    REQUIRE_THAT(aimedShareAt(260.0f, 50.0f, 200.0f), WithinAbs(farAimedShare, 1e-6));
    // With no exploration sphere beyond the defence, the share stays as it was.
    REQUIRE_THAT(aimedShareAt(120.0f, 50.0f, 0.0f), WithinAbs(aimedShare, 1e-6));

    // With the ship at the edge of the exploration sphere, about half head for it.
    MeteoroidField field(2025);
    const Vec3 ship{0.0f, 0.0f, -199.0f};
    int aimed = 0;
    constexpr int born = 2000;
    for (int i = 0; i < born; ++i) {
        field.update(1e-3f, bounds, Difficulty::Extreme, ship, 200.0f);
        aimed += field.meteoroids().back().aimed ? 1 : 0;
        field.clear();
    }
    const float share = static_cast<float>(aimed) / static_cast<float>(born);
    REQUIRE(share > 0.40f);
    REQUIRE(share < 0.60f);
}

TEST_CASE("no meteoroid is born near the ship, even with the ship far out by the edge")
{
    MeteoroidField field(2026);
    const Vec3 ship{0.0f, 120.0f, -158.0f}; // about 198 from the centre
    for (int i = 0; i < 2000; ++i) {
        field.update(1e-3f, bounds, Difficulty::Extreme, ship, 200.0f);
        const Meteoroid& newest = field.meteoroids().back();
        REQUIRE(length(newest.position - ship) > meteoroid_field::clearOfShipAtBirth - 0.1f);
        field.clear();
    }
}

TEST_CASE("a meteoroid near the ship is solid, however far it is from the centre")
{
    MeteoroidField field(2027);
    const Vec3 ship{0.0f, 0.0f, -195.0f};
    Meteoroid rock = makeMeteoroid(0, MeteoroidSize::Large, 7, {0.0f, 20.0f, -230.0f});
    rock.velocity = {};
    rock.visibility = 0.0f;
    field.add(rock);

    // Hold off any new birth: one large meteoroid every few seconds would
    // only crowd the test.
    for (int f = 0; f < 60 * 3; ++f) {
        field.update(frame, bounds, Difficulty::Easy, ship, 200.0f);
    }
    const auto it = std::find_if(field.meteoroids().begin(), field.meteoroids().end(),
        [](const Meteoroid& m) { return m.velocity == Vec3{}; });
    REQUIRE(it != field.meteoroids().end());
    REQUIRE_THAT(it->visibility, WithinAbs(1.0, 1e-6));
}

TEST_CASE("a meteoroid's look never jumps, even when the ship moves far at once")
{
    MeteoroidField field(2028);
    std::optional<Vec3> ship = Vec3{};
    std::vector<std::pair<int, float>> before;
    const float mostChange = frame / meteoroid_field::fadeSeconds + 1e-5f;

    for (int f = 0; f < 60 * 40; ++f) {
        // The ship sits at the centre, jumps to the edge, then is gone a while.
        if (f == 60 * 15) {
            ship = Vec3{0.0f, 0.0f, -199.0f};
        }
        if (f == 60 * 30) {
            ship.reset();
        }
        field.update(frame, bounds, Difficulty::Extreme, ship, 200.0f);
        for (const Meteoroid& meteoroid : field.meteoroids()) {
            const auto was = std::find_if(before.begin(), before.end(),
                [&](const auto& entry) { return entry.first == meteoroid.id; });
            if (was != before.end()) {
                REQUIRE(std::abs(meteoroid.visibility - was->second) <= mostChange);
            }
        }
        before.clear();
        for (const Meteoroid& meteoroid : field.meteoroids()) {
            before.emplace_back(meteoroid.id, meteoroid.visibility);
        }
    }
}

TEST_CASE("a meteoroid far from the centre stays while it is near the ship, and goes once far from both")
{
    MeteoroidField field(2029);
    const Vec3 ship{0.0f, 0.0f, -199.0f};
    Meteoroid rock = makeMeteoroid(0, MeteoroidSize::Large, 9, {0.0f, 0.0f, -245.0f});
    rock.velocity = {0.0f, 0.0f, -8.0f}; // going away from the centre
    field.add(rock);
    auto rockIsThere = [&field] {
        return std::any_of(field.meteoroids().begin(), field.meteoroids().end(),
            [](const Meteoroid& m) { return m.velocity == Vec3{0.0f, 0.0f, -8.0f}; });
    };

    field.update(frame, bounds, Difficulty::Easy, ship, 200.0f);
    REQUIRE(rockIsThere()); // 46 from the ship: still in view

    // At 8 units a second it is 240 from the ship after about 25 seconds,
    // then fades away and is gone.
    for (int f = 0; f < 60 * 40; ++f) {
        field.update(frame, bounds, Difficulty::Easy, ship, 200.0f);
    }
    REQUIRE_FALSE(rockIsThere());
}

TEST_CASE("the lasers say the size of each meteoroid they hit, for the score")
{
    MeteoroidField field;
    field.spawn(bounds);
    Lasers lasers = firedAt(field.meteoroids()[0].position);
    std::vector<MeteoroidSize> hits;
    for (int i = 0; i < 120 && hits.empty() && !lasers.inFlight().empty(); ++i) {
        lasers.update(frame, bounds);
        hits = field.hitWith(lasers, Difficulty::Easy);
    }
    REQUIRE(hits == std::vector<MeteoroidSize>{MeteoroidSize::Large});
}

TEST_CASE("without spawning no meteoroid is born, and those there still move")
{
    MeteoroidField field;
    Meteoroid slow = makeMeteoroid(0, MeteoroidSize::Large, 6, {0.0f, 0.0f, -30.0f});
    slow.slow = true;
    slow.velocity = {meteoroid_field::slowSpeed, 0.0f, 0.0f};
    field.add(slow);
    for (int i = 0; i < 600; ++i) {
        field.update(1.0f / 60.0f, BoundsSphere{}, Difficulty::Extreme, Vec3{}, 200.0f, false);
    }
    REQUIRE(field.meteoroids().size() == 1);
    REQUIRE_THAT(field.meteoroids().front().position.x,
        Catch::Matchers::WithinAbs(10.0f * meteoroid_field::slowSpeed, 0.05f));
}
