#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/flight.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using Catch::Matchers::WithinAbs;

namespace {

// Everything the player can press at once: move, turn, fire.
FlightInput everything()
{
    FlightInput input;
    input.camera.forward = 1.0f;
    input.camera.right = 1.0f;
    input.camera.up = 1.0f;
    input.camera.lookRight = 100.0f;
    input.fire = true;
    return input;
}

// Flies the ship, without turning, towards `target`, easing off as it
// nears it: the ship looks towards -Z, so W goes to -Z, D to +X, E to +Y.
// Says whether it got there.
bool flyTo(Flight& flight, Vec3 target)
{
    const float frame = 1.0f / 60.0f;
    Vec3 last = flight.camera().position();
    for (int i = 0; i < 60 * 20; ++i) {
        const Vec3 at = flight.camera().position();
        const Vec3 velocity = (at - last) * (1.0f / frame);
        last = at;
        const Vec3 toGo = target - at;
        if (length(toGo) < 0.5f && length(velocity) < 1.0f) {
            return true;
        }
        const Vec3 push = toGo * 0.6f - velocity * 0.5f;
        FlightInput input;
        input.camera.forward = std::clamp(-push.z, -1.0f, 1.0f);
        input.camera.right = std::clamp(push.x, -1.0f, 1.0f);
        input.camera.up = std::clamp(push.y, -1.0f, 1.0f);
        flight.update(frame, frame, input, Difficulty::Normal);
    }
    return false;
}

// Turns the ship at once to look at `target`, and fires until the alien
// whose turn it is has been hit, or a second has passed. Says how many
// indicators were reached meanwhile.
int shootAt(Flight& flight, Vec3 target)
{
    const FreeCamera& camera = flight.camera();
    const Vec3 to = normalized(target - camera.position());
    float turn = std::atan2(to.x, -to.z) - camera.yaw();
    turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
    FlightInput look;
    look.camera.lookRight = turn / FreeCamera::lookSensitivity;
    look.camera.lookUp = (std::asin(to.y) - camera.pitch()) / FreeCamera::lookSensitivity;
    flight.update(0.0f, 0.0f, look, Difficulty::Normal);

    const int before = flight.aliens().hitCount();
    FlightInput fire;
    fire.fire = true;
    int reached = 0;
    for (int i = 0; i < 60 && flight.aliens().hitCount() == before; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
        reached += flight.indicatorsReached();
    }
    return reached;
}

} // namespace

TEST_CASE("without a mission the ship moves, turns and fires")
{
    Flight flight{tutorialMap()};
    for (int i = 0; i < 30; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, everything(), Difficulty::Normal);
    }
    REQUIRE(length(flight.camera().position()) > 0.5f);
    REQUIRE(flight.camera().yaw() > 0.0f);
    REQUIRE_FALSE(flight.lasers().inFlight().empty());
}

TEST_CASE("in Guardati intorno the ship only looks round, and no meteoroid comes")
{
    Flight flight{tutorialMap()};
    flight.startMission(tutorialMission(flight.bounds().centre, Difficulty::Normal));
    REQUIRE(flight.buoys().buoys().size() == 4);

    for (int i = 0; i < 600; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, everything(), Difficulty::Extreme);
    }
    REQUIRE(flight.camera().yaw() > 0.0f);
    REQUIRE_THAT(length(flight.camera().position()), WithinAbs(0.0f, 1e-5));
    REQUIRE(flight.lasers().inFlight().empty());
    REQUIRE(flight.meteoroids().empty());
}

TEST_CASE("the scene's time passes as it is handed over, apart from real time")
{
    Flight flight{tutorialMap()};
    flight.update(1.0f, 0.25f, FlightInput{}, Difficulty::Normal);
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.25f, 1e-6));
    flight.update(1.0f, 0.0f, FlightInput{}, Difficulty::Normal);
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.25f, 1e-6));
}

TEST_CASE("reset brings the flight back to the start, with no mission and no buoys")
{
    Flight flight{tutorialMap()};
    flight.startMission(tutorialMission(flight.bounds().centre, Difficulty::Normal));
    flight.update(1.0f, 1.0f, everything(), Difficulty::Normal);

    flight.reset();
    REQUIRE_FALSE(flight.missionDirector().has_value());
    REQUIRE(flight.buoys().buoys().empty());
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.0f, 1e-6));
    REQUIRE_THAT(flight.camera().yaw(), WithinAbs(0.0f, 1e-6));
}

TEST_CASE("the flight says when the ship fired a pair of lasers, for the shot's sound")
{
    Flight flight{tutorialMap()};
    FlightInput fire;
    fire.fire = true;
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 1);

    // Too soon after the last shot: nothing fired, no sound.
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 0);

    // No click, no shot.
    flight.update(1.0f, 1.0f, FlightInput{}, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 0);
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 1);
}

TEST_CASE("a micro mission without firing makes no shot and no sound")
{
    Flight flight{tutorialMap()};
    flight.startMission(tutorialMission(flight.bounds().centre, Difficulty::Normal));
    FlightInput fire;
    fire.fire = true;
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 0);
}

TEST_CASE("Guardati intorno puts no rings on the stage")
{
    Flight flight{tutorialMap()};
    flight.startMission(tutorialMission(flight.bounds().centre, Difficulty::Normal));
    REQUIRE(flight.rings().size() == 0);
}

TEST_CASE("in Muoviti the ship flies through the three rings, one at a time, up to the objective")
{
    Flight flight{tutorialMap()};
    const MicroMission move = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[1];
    flight.startMission(Mission{"Prova", {move}});
    REQUIRE(flight.rings().size() == 3);
    REQUIRE(flight.missionDirector()->objective().total == 3);

    // Ahead, through the first.
    REQUIRE(flyTo(flight, {0.0f, 0.0f, -26.0f}));
    REQUIRE(flight.missionDirector()->done() == 1);
    // To the side, through the second.
    REQUIRE(flyTo(flight, {8.0f, 0.0f, -20.0f}));
    REQUIRE(flyTo(flight, {22.0f, 0.0f, -20.0f}));
    REQUIRE(flight.missionDirector()->done() == 2);
    // Up, through the third.
    REQUIRE(flyTo(flight, {15.0f, 6.0f, -20.0f}));
    REQUIRE(flyTo(flight, {15.0f, 18.0f, -20.0f}));
    REQUIRE(flight.missionDirector()->done() == 3);
    REQUIRE(flight.missionDirector()->objectiveReached());
    REQUIRE(flight.lasers().inFlight().empty());
    REQUIRE(flight.meteoroids().empty());
}

TEST_CASE("Guardati intorno and Muoviti put no aliens on the stage")
{
    Flight flight{tutorialMap()};
    const Mission tutorial = tutorialMission(flight.bounds().centre, Difficulty::Normal);
    flight.startMission(tutorial);
    REQUIRE(flight.aliens().size() == 0);
    flight.startMission(Mission{"Prova", {tutorial.microMissions[1]}});
    REQUIRE(flight.aliens().size() == 0);
}

TEST_CASE("after Muoviti comes Spara where the ship is, and the ship hits the three aliens one at a time")
{
    Flight flight{tutorialMap()};
    const Mission tutorial = tutorialMission(flight.bounds().centre, Difficulty::Normal);
    flight.startMission(Mission{"Prova", {tutorial.microMissions[1], tutorial.microMissions[2]}});

    // Muoviti, the three rings.
    REQUIRE(flyTo(flight, {0.0f, 0.0f, -26.0f}));
    REQUIRE(flyTo(flight, {8.0f, 0.0f, -20.0f}));
    REQUIRE(flyTo(flight, {22.0f, 0.0f, -20.0f}));
    REQUIRE(flyTo(flight, {15.0f, 6.0f, -20.0f}));
    REQUIRE(flyTo(flight, {15.0f, 18.0f, -20.0f}));
    // "Completato" for two seconds (they may have passed while the ship
    // came to rest), then Spara, with the ship where it is.
    for (int i = 0; i < 150 && flight.missionDirector()->currentIndex() == 0; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
    }
    REQUIRE(flight.missionDirector()->current().name == "Spara");
    REQUIRE(length(flight.camera().position() - Vec3{15.0f, 18.0f, -20.0f}) < 1.0f);
    REQUIRE(flight.aliens().size() == 3);
    REQUIRE(flight.missionDirector()->objective().total == 3);
    for (int target = 0; target < 3; ++target) {
        REQUIRE(shootAt(flight, flight.aliens().next()->position) == 1);
        REQUIRE(flight.missionDirector()->done() == target + 1);
    }
    REQUIRE(flight.missionDirector()->objectiveReached());
    REQUIRE(flight.meteoroids().empty());
}

TEST_CASE("Missione aggiornata! shows when the mission starts and whenever a new micro mission does")
{
    Flight flight{tutorialMap()};
    REQUIRE(flight.missionNotice().phase() == NoticePhase::Hidden);
    // A first micro mission with nothing to reach is reached at once.
    const MicroMission nothingToDo;
    const MicroMission shoot = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[2];
    flight.startMission(Mission{"Prova", {nothingToDo, shoot}});
    REQUIRE(flight.missionNotice().phase() == NoticePhase::Writing);

    // The frame Spara starts, the notice starts again from the writing.
    bool restarted = false;
    for (int i = 0; i < 180 && !restarted; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
        if (flight.missionDirector()->currentIndex() == 1) {
            restarted = flight.missionNotice().phase() == NoticePhase::Writing
                && flight.missionNotice().textOpacity() == 0.0f;
            break;
        }
    }
    REQUIRE(restarted);

    // It runs on in real time and is gone.
    for (int i = 0; i < 180; ++i) {
        flight.update(1.0f / 60.0f, 0.0f, FlightInput{}, Difficulty::Normal);
    }
    REQUIRE(flight.missionNotice().phase() == NoticePhase::Hidden);

    flight.startMission(Mission{"Prova", {shoot}});
    flight.reset();
    REQUIRE(flight.missionNotice().phase() == NoticePhase::Hidden);
}

namespace {

// Each frame turns to where the nearest slow meteoroid will be when the
// lasers get there, and fires, until none is left or `seconds` pass. Says
// how many indicators were reached meanwhile.
int clearSlowMeteoroids(Flight& flight, float seconds)
{
    int reached = 0;
    const float frame = 1.0f / 60.0f;
    for (float passed = 0.0f; passed < seconds && !flight.slowMeteoroids().empty(); passed += frame) {
        FlightInput input;
        const FreeCamera& camera = flight.camera();
        const Vec3 eye = camera.position();
        const Meteoroid* target = nullptr;
        for (const Meteoroid& meteoroid : flight.meteoroids()) {
            if (meteoroid.slow && (target == nullptr
                || length(meteoroid.position - eye) < length(target->position - eye))) {
                target = &meteoroid;
            }
        }
        if (target != nullptr) {
            const float time = length(target->position - eye) / laser_shot::speed;
            const Vec3 to = normalized(target->position + target->velocity * time - eye);
            float turn = std::atan2(to.x, -to.z) - camera.yaw();
            turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
            input.camera.lookRight = turn / FreeCamera::lookSensitivity;
            input.camera.lookUp = (std::asin(to.y) - camera.pitch()) / FreeCamera::lookSensitivity;
            input.fire = true;
        }
        flight.update(frame, frame, input, Difficulty::Normal);
        reached += flight.indicatorsReached();
    }
    return reached;
}

} // namespace

TEST_CASE("Il primo meteoroide puts one large slow meteoroid ahead of the ship, and no other comes")
{
    Flight flight{tutorialMap()};
    const MicroMission first = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[3];
    flight.startMission(Mission{"Prova", {first}});
    REQUIRE(flight.meteoroids().size() == 1);
    const Meteoroid& meteoroid = flight.meteoroids().front();
    REQUIRE(meteoroid.size == MeteoroidSize::Large);
    REQUIRE(meteoroid.slow);
    REQUIRE_THAT(length(meteoroid.velocity), WithinAbs(meteoroid_field::slowSpeed, 1e-4));
    const Vec3 ahead = meteoroid.position - flight.shipPose().position;
    REQUIRE_THAT(length(ahead), WithinAbs(tutorial::firstMeteoroidAhead, 1e-3));
    REQUIRE(dot(normalized(ahead), flight.camera().forward()) > 0.99f);
    REQUIRE(flight.slowMeteoroids().size() == 1);

    // It drifts on slowly, alone.
    for (int i = 0; i < 600; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Extreme);
    }
    REQUIRE(flight.meteoroids().size() == 1);
}

TEST_CASE("destroying the meteoroid and all its pieces reaches the objective, one ding each, at Normale 7")
{
    Flight flight{tutorialMap()};
    const MicroMission first = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[3];
    flight.startMission(Mission{"Prova", {first}});
    const int reached = clearSlowMeteoroids(flight, 60.0f);
    REQUIRE(flight.slowMeteoroids().empty());
    REQUIRE(reached == 7);
    REQUIRE(flight.missionDirector()->done() == 7);
    REQUIRE(flight.missionDirector()->objectiveReached());
}

TEST_CASE("outside a micro mission that counts them, a meteoroid hit makes no ding")
{
    Flight flight{tutorialMap()};
    Meteoroid slow = makeMeteoroid(0, MeteoroidSize::Large, 8, flight.camera().forward() * 30.0f);
    slow.slow = true;
    flight.meteoroidFieldForTests().clear();
    flight.meteoroidFieldForTests().add(slow);
    const int reached = clearSlowMeteoroids(flight, 30.0f);
    REQUIRE(flight.slowMeteoroids().empty());
    REQUIRE(reached == 0);
}

namespace {

// A flight on "Lo scudo" alone.
Flight shieldDrill()
{
    Flight flight{tutorialMap()};
    const MicroMission shield = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[4];
    flight.startMission(Mission{"Prova", {shield}});
    return flight;
}

} // namespace

TEST_CASE("Lo scudo sends one large meteoroid from ahead straight at the ship, with the shield charged")
{
    Flight flight = shieldDrill();
    REQUIRE(flight.shield().charged());
    REQUIRE(flight.meteoroids().size() == 1);
    const Meteoroid& meteoroid = flight.meteoroids().front();
    REQUIRE(meteoroid.size == MeteoroidSize::Large);
    const Vec3 ship = flight.shipPose().position;
    REQUIRE_THAT(length(meteoroid.position - ship), WithinAbs(tutorial::drillMeteoroidAhead, 1e-3));
    REQUIRE(dot(normalized(ship - meteoroid.position), normalized(meteoroid.velocity)) > 0.999f);
    REQUIRE(flight.bonuses().items().empty());
}

TEST_CASE("the shield turns it away, a recharge shows ahead, and taking it is the second step")
{
    Flight flight = shieldDrill();
    int reached = 0;
    for (int i = 0; i < 60 * 8 && flight.missionDirector()->done() == 0; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
        reached += flight.indicatorsReached();
    }
    REQUIRE(flight.missionDirector()->done() == 1);
    REQUIRE(reached == 1);
    REQUIRE_FALSE(flight.shield().charged());
    REQUIRE(flight.shipLife().alive());
    REQUIRE(flight.bonuses().items().size() == 1);
    const Bonus recharge = flight.bonuses().items().front();
    REQUIRE(recharge.kind == BonusKind::ShieldRecharge);
    REQUIRE_THAT(length(recharge.position - flight.shipPose().position),
        WithinAbs(tutorial::drillBonusAhead, 0.5));

    // Ahead and higher up, off the meteoroid's way.
    const Vec3 toBonus = normalized(recharge.position - flight.shipPose().position);
    REQUIRE(dot(toBonus, flight.camera().forward()) > 0.5f);
    REQUIRE(dot(toBonus, cross(flight.camera().right(), flight.camera().forward())) > 0.5f);

    // Turn to it and fly into it.
    const FreeCamera& camera = flight.camera();
    FlightInput look;
    float turn = std::atan2(toBonus.x, -toBonus.z) - camera.yaw();
    turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
    look.camera.lookRight = turn / FreeCamera::lookSensitivity;
    look.camera.lookUp = (std::asin(toBonus.y) - camera.pitch()) / FreeCamera::lookSensitivity;
    flight.update(0.0f, 0.0f, look, Difficulty::Normal);
    FlightInput forward;
    forward.camera.forward = 1.0f;
    for (int i = 0; i < 60 * 5 && flight.missionDirector()->done() == 1; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, forward, Difficulty::Normal);
        reached += flight.indicatorsReached();
    }
    REQUIRE(flight.missionDirector()->done() == 2);
    REQUIRE(reached == 2);
    REQUIRE(flight.shield().charged());
    REQUIRE(flight.missionDirector()->objectiveReached());
}

TEST_CASE("a meteoroid of the drill dodged goes by, and another one comes")
{
    Flight flight = shieldDrill();
    const int first = flight.meteoroids().front().id;
    FlightInput aside;
    aside.camera.right = 1.0f;
    bool another = false;
    for (int i = 0; i < 60 * 10 && !another; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, aside, Difficulty::Normal);
        for (const Meteoroid& meteoroid : flight.meteoroids()) {
            another = another || meteoroid.id != first;
        }
    }
    REQUIRE(another);
    REQUIRE(flight.missionDirector()->done() == 0);
    REQUIRE(flight.shield().charged());
}

TEST_CASE("Fuori dalla sfera di difesa: out through the ring, the shield holds, back inside it charges again")
{
    Flight flight{tutorialMap()};
    const MicroMission outside = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[5];
    flight.startMission(Mission{"Prova", {outside}});
    REQUIRE_FALSE(flight.shield().charged());
    REQUIRE(flight.rings().size() == 1);
    const RingGate ring = *flight.rings().next();
    REQUIRE_THAT(length(ring.centre - flight.bounds().centre), WithinAbs(tutorial::exitRingDistance, 1e-3));
    REQUIRE(length(ring.centre - flight.bounds().centre) > flight.bounds().radius);
    REQUIRE(dot(ring.normal, flight.camera().forward()) > 0.99f);

    // Inside before the ring does not count.
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
    REQUIRE(flight.shipInsideDefence());
    REQUIRE(flight.missionDirector()->done() == 0);

    // Out through the ring.
    REQUIRE(flyTo(flight, ring.centre + ring.normal * 6.0f));
    REQUIRE(flight.missionDirector()->done() == 1);
    REQUIRE_FALSE(flight.shipInsideDefence());
    const float heldAt = flight.shield().charge();
    REQUIRE(heldAt < 1.0f);
    for (int i = 0; i < 120; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
    }
    REQUIRE(flight.shield().charge() == heldAt);

    // Back inside.
    REQUIRE(flyTo(flight, {0.0f, 0.0f, -40.0f}));
    REQUIRE(flight.missionDirector()->done() == 2);
    REQUIRE(flight.missionDirector()->objectiveReached());
    const float backAt = flight.shield().charge();
    for (int i = 0; i < 60; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
    }
    REQUIRE(flight.shield().charge() > backAt);
}

TEST_CASE("in Difendi la sfera the stream comes, and every meteoroid hit counts")
{
    Flight flight{tutorialMap()};
    const MicroMission defend = tutorialMission(flight.bounds().centre, Difficulty::Normal).microMissions[6];
    flight.startMission(Mission{"Prova", {defend}});
    // The stream: meteoroids are born, none of them slow.
    for (int i = 0; i < 60; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, FlightInput{}, Difficulty::Normal);
    }
    REQUIRE_FALSE(flight.meteoroids().empty());
    REQUIRE(flight.slowMeteoroids().empty());

    // One put ahead, destroyed with all its pieces: seven hits at Normale.
    Meteoroid ahead = makeMeteoroid(0, MeteoroidSize::Large, 9, flight.camera().forward() * 30.0f);
    ahead.slow = true;
    flight.meteoroidFieldForTests().add(ahead);
    const int reached = clearSlowMeteoroids(flight, 60.0f);
    REQUIRE(reached >= 7);
    REQUIRE(flight.missionDirector()->done() >= 7);
}

TEST_CASE("the flight shows the defence sphere only in a micro mission that shows it")
{
    Flight flight{tutorialMap()};
    REQUIRE_FALSE(flight.showsDefenceSphere());
    const Mission tutorial = tutorialMission(flight.bounds().centre, Difficulty::Normal);
    flight.startMission(Mission{"Prova", {tutorial.microMissions[5]}});
    REQUIRE_FALSE(flight.showsDefenceSphere());
    flight.startMission(Mission{"Prova", {tutorial.microMissions[6]}});
    REQUIRE(flight.showsDefenceSphere());
    flight.reset();
    REQUIRE_FALSE(flight.showsDefenceSphere());
}
