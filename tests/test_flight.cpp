#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/flight.h"

#include <algorithm>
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

} // namespace

TEST_CASE("without a mission the ship moves, turns and fires")
{
    Flight flight;
    for (int i = 0; i < 30; ++i) {
        flight.update(1.0f / 60.0f, 1.0f / 60.0f, everything(), Difficulty::Normal);
    }
    REQUIRE(length(flight.camera().position()) > 0.5f);
    REQUIRE(flight.camera().yaw() > 0.0f);
    REQUIRE_FALSE(flight.lasers().inFlight().empty());
}

TEST_CASE("in Guardati intorno the ship only looks round, and no meteoroid comes")
{
    Flight flight;
    flight.startMission(tutorialMission(flight.bounds().centre));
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
    Flight flight;
    flight.update(1.0f, 0.25f, FlightInput{}, Difficulty::Normal);
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.25f, 1e-6));
    flight.update(1.0f, 0.0f, FlightInput{}, Difficulty::Normal);
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.25f, 1e-6));
}

TEST_CASE("reset brings the flight back to the start, with no mission and no buoys")
{
    Flight flight;
    flight.startMission(tutorialMission(flight.bounds().centre));
    flight.update(1.0f, 1.0f, everything(), Difficulty::Normal);

    flight.reset();
    REQUIRE_FALSE(flight.missionDirector().has_value());
    REQUIRE(flight.buoys().buoys().empty());
    REQUIRE_THAT(flight.elapsedSeconds(), WithinAbs(0.0f, 1e-6));
    REQUIRE_THAT(flight.camera().yaw(), WithinAbs(0.0f, 1e-6));
}

TEST_CASE("the flight says when the ship fired a pair of lasers, for the shot's sound")
{
    Flight flight;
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
    Flight flight;
    flight.startMission(tutorialMission(flight.bounds().centre));
    FlightInput fire;
    fire.fire = true;
    flight.update(1.0f / 60.0f, 1.0f / 60.0f, fire, Difficulty::Normal);
    REQUIRE(flight.shotsFired() == 0);
}

TEST_CASE("Guardati intorno puts no rings on the stage")
{
    Flight flight;
    flight.startMission(tutorialMission(flight.bounds().centre));
    REQUIRE(flight.rings().size() == 0);
}

TEST_CASE("in Muoviti the ship flies through the three rings, one at a time, up to the objective")
{
    Flight flight;
    const MicroMission move = tutorialMission(flight.bounds().centre).microMissions[1];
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
