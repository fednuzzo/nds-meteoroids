#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/debug_scene.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

void press(DebugScene& scene, bool DebugSceneInput::*key)
{
    DebugSceneInput input;
    input.*key = true;
    scene.update(input, 0.0f);
}

bool everythingShown(const DebugScene& scene)
{
    const DebugToggles& toggles = scene.toggles();
    return toggles.boundsSphere && toggles.centreMarker && toggles.infoPanel
        && toggles.distantStars && toggles.sun && toggles.planets && toggles.ship
        && toggles.aim && toggles.buoys && toggles.objectives
        && toggles.wind;
}

// What the options hand over when one of them is switched off.
DebugToggles withOff(bool DebugToggles::*option)
{
    DebugToggles toggles;
    toggles.*option = false;
    return toggles;
}

} // namespace

TEST_CASE("everything is shown when the debug scene starts")
{
    const DebugScene scene;
    REQUIRE(everythingShown(scene));
}

TEST_CASE("a scene can start with the options given, such as the saved ones")
{
    DebugToggles saved;
    saved.infoPanel = false;

    const DebugScene scene(saved);
    REQUIRE(scene.toggles() == saved);
}

TEST_CASE("the scene shows what the options handed over say, one thing at a time")
{
    bool DebugToggles::*const options[] = {
        &DebugToggles::boundsSphere,
        &DebugToggles::centreMarker,
        &DebugToggles::infoPanel,
        &DebugToggles::distantStars,
        &DebugToggles::sun,
        &DebugToggles::planets,
        &DebugToggles::ship,
        &DebugToggles::aim,
        &DebugToggles::buoys,
        &DebugToggles::objectives,
        &DebugToggles::wind,
    };

    for (int i = 0; i < 11; ++i) {
        DebugScene scene;

        scene.setToggles(withOff(options[i]));
        for (int j = 0; j < 11; ++j) {
            REQUIRE(scene.toggles().*options[j] == (i != j));
        }

        scene.setToggles(DebugToggles{});
        REQUIRE(everythingShown(scene));
    }
}

TEST_CASE("a hidden sphere still keeps the player inside the exploration sphere")
{
    DebugScene scene;
    scene.setToggles(withOff(&DebugToggles::boundsSphere));
    REQUIRE_FALSE(scene.toggles().boundsSphere);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    // Long enough to reach the edge of the exploration sphere, with nothing
    // in the way.
    for (int frame = 0; frame < 60 * 30; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear();
    }

    const float limit = scene.exploration().radius - BoundsSphere::edgeMargin;
    REQUIRE(length(scene.camera().position()) <= limit + 1e-3f);
}

TEST_CASE("R puts camera and time back as they were on entering")
{
    DebugScene scene;

    // Turn, fly to the edge, stop and slow the time.
    DebugSceneInput turnAndFly;
    turnAndFly.camera.lookRight = 300.0f;
    turnAndFly.camera.lookUp = 100.0f;
    scene.update(turnAndFly, 0.0f);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60 * 10; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
    }
    press(scene, &DebugSceneInput::toggleSlowMotion);
    press(scene, &DebugSceneInput::togglePause);

    press(scene, &DebugSceneInput::reset);

    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(0.0, 1e-6));
    REQUIRE(scene.camera().yaw() == 0.0f);
    REQUIRE(scene.camera().pitch() == 0.0f);
    REQUIRE_FALSE(scene.clock().isPaused());
    REQUIRE_FALSE(scene.clock().isSlowMotion());
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
}

TEST_CASE("R leaves the options as they are")
{
    DebugScene scene;
    DebugToggles options;
    options.centreMarker = false;
    options.distantStars = false;
    scene.setToggles(options);

    press(scene, &DebugSceneInput::reset);

    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE_FALSE(scene.toggles().centreMarker);
    REQUIRE(scene.toggles().infoPanel);
    REQUIRE_FALSE(scene.toggles().distantStars);
}

TEST_CASE("R leaves the mouse as it is")
{
    DebugScene scene;
    press(scene, &DebugSceneInput::toggleMouse); // release it

    press(scene, &DebugSceneInput::reset);

    REQUIRE_FALSE(scene.isMouseCaptured());
}

TEST_CASE("the debug scene's sky lies far beyond the exploration sphere")
{
    const DebugScene scene;

    REQUIRE(scene.distantStars().size() == static_cast<std::size_t>(debugMap().distantStarCount));
    for (const DistantStar& star : scene.distantStars()) {
        REQUIRE_THAT(length(star.position - scene.bounds().centre),
            WithinAbs(debugMap().distantStarRadius, 1e-3));
    }
    REQUIRE(debugMap().distantStarRadius > 10.0f * scene.exploration().radius);
}

TEST_CASE("no planet, cloud or ring comes inside the exploration sphere")
{
    const DebugScene scene;
    // Clear of the exploration sphere by a wide margin, wherever the planets
    // are along their orbits.
    const float clearBy = 0.5f * scene.exploration().radius;

    REQUIRE(scene.planets().size() == scene.planetParticles().size());
    for (std::size_t i = 0; i < scene.planets().size(); ++i) {
        const PlanetPlan& plan = scene.planets()[i].plan;
        const float reach = planetReach(plan, scene.planetParticles()[i]);
        REQUIRE(plan.orbit.distance - reach > scene.exploration().radius + clearBy);
    }
    REQUIRE(planet_system::innermostOrbit - planet_system::largestRadius
        > scene.exploration().radius + clearBy);
    REQUIRE(planet_particles::ringClosestToCentre > scene.exploration().radius);
}

TEST_CASE("the scene is drawn out to the farthest stars, seen from the edge")
{
    const DebugScene scene;
    // A star on the far side, seen from the opposite edge of the exploration
    // sphere, with room to spare for its size and glow.
    const float farthestSeen = debugMap().distantStarRadius + scene.exploration().radius;
    REQUIRE(debugMap().farthestDrawn > 1.2f * farthestSeen);
    REQUIRE(Flight::nearestDrawn > 0.0f);
    // Nearer than the ship's shield, which the eye looks at from behind, so
    // nothing of it is cut.
    const float toShip = length(scene.viewPoint().eye - scene.shipPose().position);
    REQUIRE(toShip > shield::radius);
    REQUIRE(Flight::nearestDrawn < 0.5f * (toShip - shield::radius));
}

TEST_CASE("the sun stands beyond where the planets will be, and before the stars")
{
    const DebugScene scene;
    const float sunDistance = length(scene.light().sunPosition - scene.bounds().centre);

    REQUIRE_THAT(sunDistance, WithinAbs(debugMap().sunDistance, 1e-2));
    // Even the farthest and largest planet stays clear of the sun.
    REQUIRE(sunDistance - debugMap().sunRadius
        > planet_system::outermostOrbit + planet_system::largestRadius);
    REQUIRE(sunDistance + debugMap().sunRadius < debugMap().distantStarRadius);
}

TEST_CASE("the sun is up and to the right of where the player first looks")
{
    const DebugScene scene;
    const Vec3 sun = scene.light().sunPosition;

    REQUIRE(sun.x > 0.0f); // right
    REQUIRE(sun.y > 0.0f); // up
    REQUIRE(sun.z < 0.0f); // ahead: the camera first looks towards -Z
}

TEST_CASE("hiding the sun keeps its light")
{
    DebugScene scene;
    const SceneLight before = scene.light();
    scene.setToggles(withOff(&DebugToggles::sun));

    REQUIRE(scene.light().sunPosition.x == before.sunPosition.x);
    REQUIRE(scene.light().intensity == before.intensity);
}

TEST_CASE("the scene's planets go round between the boundary sphere and the sun")
{
    const DebugScene scene;
    REQUIRE(scene.planets().size() >= planet_system::fewestPlanets);
    REQUIRE(scene.planets().size() <= planet_system::mostPlanets);
    for (const PlanetPose& pose : scene.planetPoses()) {
        const float distance = length(pose.centre - scene.bounds().centre);
        REQUIRE(distance >= planet_system::innermostOrbit - 1e-2f);
        REQUIRE(distance - planet_system::largestRadius > scene.bounds().radius);
    }
}

TEST_CASE("the planets follow the scene's time: they stop with it, and R takes them back")
{
    DebugScene scene;
    const std::vector<PlanetPose> start = scene.planetPoses();

    DebugSceneInput nothing;
    for (int frame = 0; frame < 60 * 5; ++frame) {
        scene.update(nothing, 1.0f / 60.0f);
    }
    const std::vector<PlanetPose> later = scene.planetPoses();
    REQUIRE(length(later[0].centre - start[0].centre) > 0.0f);
    REQUIRE(later[0].spinAngle > start[0].spinAngle);

    press(scene, &DebugSceneInput::togglePause);
    for (int frame = 0; frame < 60; ++frame) {
        scene.update(nothing, 1.0f / 60.0f);
    }
    REQUIRE(scene.planetPoses()[0] == later[0]);

    press(scene, &DebugSceneInput::reset);
    REQUIRE(scene.planetPoses()[0] == start[0]);
}

TEST_CASE("on entering, the Earth is ahead of the player")
{
    const DebugScene scene;
    const std::vector<PlanetPose> poses = scene.planetPoses();
    bool earthAhead = false;
    for (std::size_t i = 0; i < poses.size(); ++i) {
        if (scene.planets()[i].plan.kind == PlanetKind::Earth) {
            const Vec3 direction = normalized(poses[i].centre - scene.camera().position());
            earthAhead = earthAhead || dot(direction, scene.camera().forward()) > 0.85f;
        }
    }
    REQUIRE(earthAhead);
}

TEST_CASE("the ship flies with the player and stays inside the exploration sphere")
{
    DebugScene scene;
    DebugSceneInput turnAndFly;
    turnAndFly.camera.lookRight = 400.0f;
    turnAndFly.camera.lookUp = 120.0f;
    scene.update(turnAndFly, 0.0f);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    // Long enough to reach the edge of the exploration sphere, with nothing
    // in the way.
    for (int frame = 0; frame < 60 * 30; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear();
    }

    const ShipPose pose = scene.shipPose();
    REQUIRE(pose.position == scene.camera().position());
    // Pointing where the player looks, give or take its lean (NDS-METEOR-41).
    REQUIRE(dot(pose.forward, scene.camera().forward()) > std::cos(ShipBank::largestPitch) - 1e-4f);
    REQUIRE(length(pose.position - scene.exploration().centre) <= scene.exploration().radius);

    // The eye follows the ship.
    const ViewPoint view = scene.viewPoint();
    REQUIRE_THAT(length(view.eye - viewPointOf(shipPoseOf(scene.camera())).eye), WithinAbs(0.0, 1e-5));

    // R takes them back to the start.
    press(scene, &DebugSceneInput::reset);
    REQUIRE_THAT(length(scene.shipPose().position), WithinAbs(0.0, 1e-6));
}

TEST_CASE("the ship leans as it turns and flies forward, the eye stays upright, R levels it")
{
    DebugScene scene;
    DebugSceneInput turnAndFly;
    turnAndFly.camera.lookRight = 8.0f; // pixels each frame: turning right
    turnAndFly.camera.forward = 1.0f;
    for (int frame = 0; frame < 30; ++frame) {
        scene.update(turnAndFly, 1.0f / 60.0f);
    }

    const ShipPose ship = scene.shipPose();
    const ViewPoint view = scene.viewPoint();
    const ShipPose level = shipPoseOf(scene.camera());
    REQUIRE(dot(ship.right(), level.up) < -0.05f);     // right wing down
    REQUIRE(dot(ship.forward, level.up) < -0.02f);     // tip down
    REQUIRE_THAT(dot(view.up, level.right()), WithinAbs(0.0, 1e-5)); // eye upright
    REQUIRE_THAT(dot(view.forward, level.forward), WithinAbs(1.0, 1e-5));

    press(scene, &DebugSceneInput::reset);
    const ShipPose afterReset = scene.shipPose();
    REQUIRE_THAT(dot(afterReset.up, shipPoseOf(scene.camera()).up), WithinAbs(1.0, 1e-5));
}

TEST_CASE("against the edge the ship stays inside without pushing outwards, and R stops it")
{
    DebugScene scene;
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    // Long enough to reach the edge of the exploration sphere, with nothing
    // in the way.
    for (int frame = 0; frame < 60 * 30; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear();
    }

    const Vec3 outward = normalized(scene.camera().position() - scene.exploration().centre);
    REQUIRE(length(scene.camera().position() - scene.exploration().centre) <= scene.exploration().radius);
    REQUIRE(dot(scene.shipVelocity(), outward) <= 1e-4f);

    press(scene, &DebugSceneInput::reset);
    REQUIRE(length(scene.shipVelocity()) == 0.0f);
}

TEST_CASE("letting go of the keys, the ship glides on a little in the scene")
{
    DebugScene scene;
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60; ++frame) {
        scene.update(forward, 1.0f / 60.0f);
    }
    const float before = scene.camera().position().z;

    DebugSceneInput nothing;
    for (int frame = 0; frame < 30; ++frame) {
        scene.update(nothing, 1.0f / 60.0f);
    }
    REQUIRE(scene.camera().position().z < before - 1.0f); // still went on
}
