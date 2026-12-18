#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/flight.h"
#include "game/sun_glare.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float degrees = 3.14159265f / 180.0f;
const Vec3 sun{0.0f, 0.0f, -1800.0f};
constexpr float sunRadius = 56.0f;

// Turns the player of `flight` to look straight at its sun.
void lookAtSun(Flight& flight)
{
    const Vec3 to = normalized(flight.light().sunPosition - flight.viewPoint().eye);
    FlightInput look;
    look.camera.lookRight = (std::atan2(to.x, -to.z) - flight.camera().yaw()) / FreeCamera::lookSensitivity;
    look.camera.lookUp = (std::asin(to.y) - flight.camera().pitch()) / FreeCamera::lookSensitivity;
    flight.update(1e-4f, 0.0f, look, Difficulty::Normal);
}

void wait(Flight& flight, float seconds)
{
    for (float passed = 0.0f; passed < seconds; passed += 1.0f / 60.0f) {
        flight.update(1.0f / 60.0f, 0.0f, FlightInput{}, Difficulty::Normal);
    }
}

} // namespace

TEST_CASE("the straighter one looks at the sun, the more it dazzles")
{
    REQUIRE(glareAt(0.0f) == 1.0f);
    float before = glareAt(sun_glare::fullWithinDegrees * degrees);
    for (float angle = 3.0f; angle < 180.0f; angle += 1.0f) {
        const float now = glareAt(angle * degrees);
        REQUIRE(now <= before);
        REQUIRE(before - now < 0.1f);
        before = now;
    }
    REQUIRE(glareAt(sun_glare::noneBeyondDegrees * degrees) < 1e-6f);
    REQUIRE(glareAt(180.0f * degrees) == 0.0f);
}

TEST_CASE("what stands before the sun covers it, all of it or only a part")
{
    REQUIRE(sunShown({}, sun, sunRadius, {}) == 1.0f);
    // A rock right before it, large enough to hide it.
    REQUIRE(sunShown({}, sun, sunRadius, {{{0.0f, 0.0f, -50.0f}, 5.0f}}) == 0.0f);
    // The same rock off to the side, and behind the eye.
    REQUIRE(sunShown({}, sun, sunRadius, {{{20.0f, 0.0f, -50.0f}, 5.0f}}) == 1.0f);
    REQUIRE(sunShown({}, sun, sunRadius, {{{0.0f, 0.0f, 50.0f}, 5.0f}}) == 1.0f);
    // Over half of it, about half is left.
    REQUIRE_THAT(sunShown({}, sun, sunRadius, {{{100.0f, 0.0f, -100.0f}, 100.0f}}), WithinAbs(0.5, 0.15));
    // Beyond it, nothing is covered.
    REQUIRE(sunShown({}, sun, sunRadius, {{{0.0f, 0.0f, -3000.0f}, 200.0f}}) == 1.0f);
}

TEST_CASE("the ship's own hull covers a sun below it")
{
    const ShipModel ship = makeShipModel();
    const ShipPose pose; // at the centre, pointing towards -Z
    const Vec3 eye = viewPointOf(pose).eye;
    const Vec3 under = eye + normalized(Vec3{0.0f, -1.0f, -1.0f}) * 1800.0f;
    REQUIRE(sunShown(eye, under, 10.0f, {}, &ship, pose) < 0.1f);
    REQUIRE(sunShown(eye, eye + sun, sunRadius, {}, &ship, pose) == 1.0f);
}

TEST_CASE("the eye is dazzled quickly and recovers more slowly")
{
    SunGlare glare;
    glare.update(1.0f, 0.1f);
    const float dazzled = glare.strength();
    REQUIRE(dazzled > 0.5f);
    glare.update(1.0f, 10.0f);
    REQUIRE_THAT(glare.strength(), WithinAbs(1.0, 1e-3));
    glare.update(0.0f, 0.1f);
    REQUIRE(1.0f - glare.strength() < dazzled);
    glare.update(0.0f, 10.0f);
    REQUIRE_THAT(glare.strength(), WithinAbs(0.0, 1e-3));
}

TEST_CASE("in flight the sun dazzles whoever turns to it, and stops when they turn away")
{
    Flight flight(tutorialMap());
    wait(flight, 1.0f);
    REQUIRE(flight.sunGlare() < 0.2f);

    lookAtSun(flight);
    wait(flight, 1.0f);
    REQUIRE(flight.sunGlare() > 0.95f);

    FlightInput away;
    away.camera.lookRight = 3.1f / FreeCamera::lookSensitivity;
    flight.update(1e-4f, 0.0f, away, Difficulty::Normal);
    wait(flight, 2.0f);
    REQUIRE(flight.sunGlare() < 0.01f);
}
