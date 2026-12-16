#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/debug_scene.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

using Catch::Matchers::WithinAbs;

namespace {

DebugSceneInput pressTab()
{
    DebugSceneInput input;
    input.toggleMouse = true;
    return input;
}

} // namespace

TEST_CASE("the debug scene says what it is")
{
    REQUIRE(std::string(DebugScene::labelText) == "SCENA DI DEBUG");
}

TEST_CASE("the mouse starts captured in the debug scene")
{
    const DebugScene scene;
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("Tab releases the mouse and Tab again captures it")
{
    DebugScene scene;

    scene.update(pressTab(), 0.0f);
    REQUIRE_FALSE(scene.isMouseCaptured());

    scene.update(pressTab(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("with the mouse captured, moving it turns the camera")
{
    DebugScene scene;
    DebugSceneInput input;
    input.camera.lookRight = 100.0f;

    scene.update(input, 0.0f);

    REQUIRE(scene.camera().yaw() > 0.0f);
}

TEST_CASE("with the mouse released, the camera does not turn but still moves")
{
    DebugScene scene;
    scene.update(pressTab(), 0.0f);

    DebugSceneInput input;
    input.camera.lookRight = 100.0f;
    input.camera.lookUp = 100.0f;
    input.camera.forward = 1.0f;
    scene.update(input, 1.0f);

    REQUIRE(scene.camera().yaw() == 0.0f);
    REQUIRE(scene.camera().pitch() == 0.0f);
    REQUIRE(scene.camera().position().z < 0.0f);
}

TEST_CASE("the player flies past the defence sphere but not out of the exploration sphere")
{
    DebugScene scene;
    const float limit = scene.exploration().radius - BoundsSphere::edgeMargin;

    // Fly forward, then diagonally up and right, for much longer than it
    // takes to reach the edge, one frame at a time. Meteoroids could get in
    // the way: the shield and the hull only matter while the ship is there.
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    DebugSceneInput diagonal;
    diagonal.camera.forward = 1.0f;
    diagonal.camera.right = 1.0f;
    diagonal.camera.up = 1.0f;

    bool wentPastDefence = false;
    for (int frame = 0; frame < 60 * 60; ++frame) {
        scene.update(frame < 60 * 30 ? forward : diagonal, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear(); // nothing in the way
        const float distance = length(scene.camera().position());
        REQUIRE(distance <= limit + 1e-3f);
        wentPastDefence = wentPastDefence || distance > scene.bounds().radius;
    }

    // After all that pushing, the player is on the edge, not stuck inside.
    REQUIRE(wentPastDefence);
    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(limit, 1e-2));
    REQUIRE(scene.edgeWarning() > 0.99f);
}

TEST_CASE("the defence sphere stays the one the meteoroids cross, inside the exploration sphere")
{
    const DebugScene scene;

    REQUIRE(scene.bounds().radius == 50.0f);
    REQUIRE(scene.exploration().radius == DebugScene::explorationRadius);
    REQUIRE(scene.exploration().radius == 4.0f * scene.bounds().radius);
    REQUIRE(scene.exploration().centre == scene.bounds().centre);
    // At the centre the edge is far away: no warning.
    REQUIRE(scene.edgeWarning() == 0.0f);
}

TEST_CASE("Space, T and N control the scene's time")
{
    DebugScene scene;

    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    REQUIRE(scene.clock().isPaused());

    DebugSceneInput t;
    t.toggleSlowMotion = true;
    scene.update(t, 0.0f);
    REQUIRE(scene.clock().isSlowMotion());

    DebugSceneInput n;
    n.stepFrame = true;
    scene.update(n, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(SceneClock::stepSeconds, 1e-6));
}

TEST_CASE("the camera still moves while the scene's time is paused")
{
    DebugScene scene;
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);

    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int frame = 0; frame < 60; ++frame) {
        scene.update(forward, 1.0f / 60.0f); // a second, speeding up
    }

    REQUIRE(scene.camera().position().z < -5.0f);
    REQUIRE(scene.clock().elapsedSeconds() == 0.0f);
}

namespace {

DebugSceneInput pressEsc()
{
    DebugSceneInput input;
    input.menu.back = true;
    return input;
}

DebugSceneInput pressEnter()
{
    DebugSceneInput input;
    input.menu.confirm = true;
    return input;
}

DebugSceneInput pressDown()
{
    DebugSceneInput input;
    input.menu.down = true;
    return input;
}

} // namespace

TEST_CASE("Esc opens the pause menu, and Esc again closes it")
{
    DebugScene scene;
    REQUIRE_FALSE(scene.pauseMenu().isOpen());

    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.pauseMenu().isOpen());

    scene.update(pressEsc(), 0.0f);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
}

TEST_CASE("with the pause menu open, the scene's time stands still")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(1.0, 1e-6));

    scene.update(pressEsc(), 1.0f); // the frame Esc is pressed counts too
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(1.0, 1e-6));
    // The pause of Space is not touched.
    REQUIRE_FALSE(scene.clock().isPaused());

    scene.update(pressEnter(), 1.0f); // Continua
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(2.0, 1e-6));
}

TEST_CASE("Continua leaves a pause of Space as it was")
{
    DebugScene scene;
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    REQUIRE(scene.clock().isPaused());

    scene.update(pressEsc(), 0.0f);
    scene.update(pressEnter(), 0.0f); // Continua
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
    REQUIRE(scene.clock().isPaused());

    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE_THAT(scene.clock().elapsedSeconds(), WithinAbs(0.0, 1e-6));
}

TEST_CASE("with the pause menu open, the camera and the test tools do nothing")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);

    DebugSceneInput everything;
    everything.camera.forward = 1.0f;
    everything.camera.lookRight = 100.0f;
    everything.toggleMouse = true;
    everything.togglePause = true;
    everything.toggleSlowMotion = true;
    everything.stepFrame = true;
    everything.reset = true;
    scene.update(everything, 1.0f);

    REQUIRE_THAT(scene.camera().position().z, WithinAbs(0.0, 1e-6));
    REQUIRE_THAT(scene.camera().yaw(), WithinAbs(0.0, 1e-6));
    REQUIRE_FALSE(scene.clock().isPaused());
    REQUIRE_FALSE(scene.clock().isSlowMotion());
    REQUIRE(scene.toggles().boundsSphere);
    REQUIRE(scene.pauseMenu().isOpen());

    // Tab was ignored too: the mouse is captured again once the menu closes.
    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("the mouse is free while the pause menu is open")
{
    DebugScene scene;
    REQUIRE(scene.isMouseCaptured());

    scene.update(pressEsc(), 0.0f);
    REQUIRE_FALSE(scene.isMouseCaptured());

    scene.update(pressEsc(), 0.0f);
    REQUIRE(scene.isMouseCaptured());
}

TEST_CASE("in the debug scene, Torna al titolo asks the game for the title")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);
    scene.update(pressDown(), 0.0f);
    scene.update(pressDown(), 0.0f);

    REQUIRE(scene.update(pressEnter(), 0.0f) == DebugSceneRequest::BackToTitle);
    REQUIRE_FALSE(scene.pauseMenu().isOpen());
}

TEST_CASE("Opzioni asks the game for the options, and the pause menu stays open under them")
{
    DebugScene scene;
    scene.update(pressEsc(), 0.0f);
    scene.update(pressDown(), 0.0f);

    REQUIRE(scene.update(pressEnter(), 0.0f) == DebugSceneRequest::OpenOptions);
    REQUIRE(scene.pauseMenu().isOpen());
    REQUIRE_FALSE(scene.isMouseCaptured());
}

TEST_CASE("without the pause menu, the scene never asks for the title")
{
    DebugScene scene;
    REQUIRE(scene.update(pressEnter(), 1.0f) == DebugSceneRequest::None);
    REQUIRE(scene.update(DebugSceneInput{}, 1.0f) == DebugSceneRequest::None);
}

TEST_CASE("a left click fires a pair of lasers, which follow the scene's time")
{
    DebugScene scene;
    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().size() == 2);

    // Paused, they stand still.
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    const Vec3 before = scene.lasers().inFlight()[0].head;
    scene.update(DebugSceneInput{}, 0.5f);
    REQUIRE(scene.lasers().inFlight()[0].head == before);

    // R takes them away.
    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.lasers().inFlight().empty());
}

TEST_CASE("with the mouse free, a click does not fire")
{
    DebugScene scene;
    DebugSceneInput tab;
    tab.toggleMouse = true;
    scene.update(tab, 0.0f);

    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().empty());
}

TEST_CASE("the ship fires again after a third of a second, with its first pair still flying")
{
    DebugScene scene;
    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    scene.update(click, 1.0f / 60.0f); // too soon: the same pair flies on
    REQUIRE(scene.lasers().inFlight().size() == 2);

    for (int frame = 0; frame < 20; ++frame) {
        scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    }
    scene.update(click, 1.0f / 60.0f);
    REQUIRE(scene.lasers().inFlight().size() == 4);
}

TEST_CASE("in the debug scene meteoroids fly through the sphere with the scene's time, and R clears them")
{
    DebugScene scene;
    REQUIRE(scene.meteoroids().empty());
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    REQUIRE(scene.meteoroids().size() == 1); // the first is born at once
    const Vec3 before = scene.meteoroids()[0].position;
    REQUIRE(length(before - scene.bounds().centre) > scene.bounds().radius);

    // Paused, it stands still.
    DebugSceneInput space;
    space.togglePause = true;
    scene.update(space, 0.0f);
    scene.update(DebugSceneInput{}, 1.0f);
    REQUIRE(scene.meteoroids()[0].position == before);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.meteoroids().empty());
    REQUIRE(scene.meteoroidField().passed() == 0);
}

TEST_CASE("in the debug scene the lasers break the meteoroids, and R sets the destroyed back to zero")
{
    DebugScene scene;
    // Each frame the player turns to where the nearest meteoroid will be
    // when the lasers get there, and clicks.
    bool hit = false;
    for (int frame = 0; frame < 60 * 60 && !hit; ++frame) {
        DebugSceneInput input;
        const Vec3 eye = scene.camera().position();
        const Meteoroid* target = nullptr;
        for (const Meteoroid& meteoroid : scene.meteoroids()) {
            if (target == nullptr
                || length(meteoroid.position - eye) < length(target->position - eye)) {
                target = &meteoroid;
            }
        }
        if (target != nullptr && length(target->position - eye) < 80.0f) {
            const float flight = length(target->position - eye) / laser_shot::speed;
            const Vec3 to = normalized(target->position + target->velocity * flight - eye);
            const float yaw = std::atan2(to.x, -to.z);
            const float pitch = std::asin(to.y);
            float turn = yaw - scene.camera().yaw();
            turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
            input.camera.lookRight = turn / FreeCamera::lookSensitivity;
            input.camera.lookUp = (pitch - scene.camera().pitch()) / FreeCamera::lookSensitivity;
            input.fire = true;
        }
        scene.update(input, 1.0f / 60.0f);
        hit = scene.meteoroidField().destroyed() > 0;
    }
    REQUIRE(hit);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.meteoroidField().destroyed() == 0);
}

TEST_CASE("in the debug scene the shield starts charged, charges with the scene's time and level, and R charges it")
{
    DebugScene scene;
    REQUIRE(scene.shield().charged());

    // Nothing reaches the ship at the centre in the first moments: the
    // first meteoroid is born far away.
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    REQUIRE(scene.shield().charged());

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.shield().charged());
    REQUIRE(scene.shield().secondsSinceHit() > shield::flashSeconds);
}

namespace {

// A meteoroid of `size` thrown at `target` from `offset` away from it.
Meteoroid thrownAt(Vec3 target, Vec3 offset, MeteoroidSize size)
{
    Meteoroid meteoroid = makeMeteoroid(0, size, 77, target + offset);
    meteoroid.velocity = normalized(offset * -1.0f) * speedOf(size);
    return meteoroid;
}

// Runs the scene on, frame by frame, with `input`, until `done` says so or
// `seconds` have passed; says whether `done` came true.
template <typename Done>
bool runUntil(DebugScene& scene, const DebugSceneInput& input, float seconds, Done done)
{
    for (float passed = 0.0f; passed < seconds; passed += 1.0f / 60.0f) {
        scene.update(input, 1.0f / 60.0f);
        if (done()) {
            return true;
        }
    }
    return false;
}

} // namespace

TEST_CASE("without its shield the ship is destroyed by a meteoroid, which bounces off whole; it comes back at the centre")
{
    DebugScene scene;
    // Fly away from the centre first, then stop.
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    runUntil(scene, forward, 1.5f, [] { return false; });
    runUntil(scene, DebugSceneInput{}, 2.0f, [] { return false; });
    const Vec3 shipAt = scene.shipPose().position;
    REQUIRE(length(shipAt - scene.bounds().centre) > 5.0f);

    // The first knock only spends the shield.
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {0.0f, 0.0f, -12.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shield().charged(); }));
    REQUIRE(scene.shipLife().alive());

    // The second, with the shield spent, destroys the ship.
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {12.0f, 0.0f, 0.0f}, MeteoroidSize::Normal));
    // Only the two thrown here are of normal size: the field's own are large.
    auto thrown = [&scene] {
        return std::count_if(scene.meteoroids().begin(), scene.meteoroids().end(),
            [](const Meteoroid& meteoroid) { return meteoroid.size == MeteoroidSize::Normal; });
    };
    REQUIRE(thrown() == 2);
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shipLife().alive(); }));
    REQUIRE(scene.shipLife().destroyed() == 1);
    REQUIRE(thrown() == 2); // the meteoroid bounced off whole
    bool goingAway = false;
    for (const Meteoroid& meteoroid : scene.meteoroids()) {
        goingAway = goingAway || (meteoroid.size == MeteoroidSize::Normal && meteoroid.velocity.x > 0.0f);
    }
    REQUIRE(goingAway);

    // While it is gone the keys neither move it nor fire.
    DebugSceneInput tryHard;
    tryHard.camera.forward = 1.0f;
    tryHard.camera.lookRight = 100.0f;
    tryHard.fire = true;
    const Vec3 heldAt = scene.camera().position();
    const float heldYaw = scene.camera().yaw();
    const auto lasersBefore = scene.lasers().inFlight().size();
    scene.update(tryHard, 1.0f / 60.0f);
    REQUIRE(scene.camera().position() == heldAt);
    REQUIRE(scene.camera().yaw() == heldYaw);
    REQUIRE(scene.lasers().inFlight().size() <= lasersBefore);

    // It comes back at the centre, with its shield charged and its gaze kept.
    REQUIRE(runUntil(scene, DebugSceneInput{}, 10.0f, [&] { return scene.shipLife().alive(); }));
    REQUIRE(scene.shipLife().secondsSinceDestroyed() >= ship_life::returnSeconds);
    REQUIRE(scene.camera().position() == scene.bounds().centre);
    REQUIRE(scene.camera().yaw() == heldYaw);
    REQUIRE(scene.shield().charged());
    REQUIRE(scene.shipLife().destroyed() == 1);
}

TEST_CASE("without its shield the ship is destroyed also when it flies into a slower meteoroid")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    Vec3 shipAt = scene.shipPose().position;
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {12.0f, 0.0f, 0.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shield().charged(); }));

    // Straight ahead, drifting away slower than the ship flies.
    shipAt = scene.shipPose().position;
    Meteoroid ahead = makeMeteoroid(0, MeteoroidSize::Large, 78, shipAt + scene.camera().forward() * 15.0f);
    ahead.velocity = scene.camera().forward() * 3.0f;
    scene.meteoroidFieldForTests().add(ahead);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    REQUIRE(runUntil(scene, forward, 5.0f, [&] { return !scene.shipLife().alive(); }));
}

TEST_CASE("R brings a destroyed ship back at once, with the count at zero")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    const Vec3 shipAt = scene.shipPose().position;
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {0.0f, 0.0f, -12.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shield().charged(); }));
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {12.0f, 0.0f, 0.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shipLife().alive(); }));

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.shipLife().alive());
    REQUIRE(scene.shipLife().destroyed() == 0);
}

TEST_CASE("in the debug scene more meteoroids come at a harder level")
{
    DebugScene easy;
    DebugScene extreme;
    easy.setDifficulty(Difficulty::Easy);
    extreme.setDifficulty(Difficulty::Extreme);
    for (int frame = 0; frame < 60 * 13 / 2; ++frame) { // six seconds and a half
        easy.update(DebugSceneInput{}, 1.0f / 60.0f);
        extreme.update(DebugSceneInput{}, 1.0f / 60.0f);
    }
    REQUIRE(easy.meteoroids().size() == 2);    // at once, then after 5 s
    REQUIRE(extreme.meteoroids().size() == 4); // at once, then at 2, 4 and 6 s
}

TEST_CASE("the debug scene keeps the level of difficulty the game hands it")
{
    DebugScene scene;
    REQUIRE(scene.difficulty() == Difficulty::Normal);
    scene.setDifficulty(Difficulty::Extreme);
    REQUIRE(scene.difficulty() == Difficulty::Extreme);
    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.difficulty() == Difficulty::Extreme); // R leaves the options alone
}

TEST_CASE("in the debug scene the shield charges only inside the defence sphere")
{
    DebugScene scene;
    scene.setDifficulty(Difficulty::Easy); // 5 seconds to charge
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    DebugSceneInput back;
    back.camera.forward = -1.0f;
    auto distance = [&scene] { return length(scene.shipPose().position - scene.bounds().centre); };
    auto runClear = [&scene](const DebugSceneInput& input, float seconds) {
        for (float passed = 0.0f; passed < seconds; passed += 1.0f / 60.0f) {
            scene.update(input, 1.0f / 60.0f);
            scene.meteoroidFieldForTests().clear(); // nothing else in the way
        }
    };

    REQUIRE(scene.shipInsideDefence());
    // Out of the defence sphere, a meteoroid spends the shield.
    runClear(forward, 8.0f);
    REQUIRE(distance() > scene.bounds().radius + 10.0f);
    REQUIRE_FALSE(scene.shipInsideDefence());
    const Vec3 shipAt = scene.shipPose().position;
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {6.0f, 0.0f, 0.0f}, MeteoroidSize::Small));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shield().charged(); }));
    REQUIRE(scene.shipLife().alive());

    // Out there it stays spent, however long the ship waits.
    const float spent = scene.shield().charge();
    runClear(DebugSceneInput{}, 10.0f);
    REQUIRE(distance() > scene.bounds().radius);
    REQUIRE_THAT(scene.shield().charge(), WithinAbs(spent, 1e-5));

    // Back inside, it charges again.
    for (float passed = 0.0f; passed < 20.0f && distance() > 20.0f; passed += 1.0f / 60.0f) {
        scene.update(back, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear();
    }
    REQUIRE(distance() < scene.bounds().radius);
    REQUIRE(scene.shipInsideDefence());
    runClear(DebugSceneInput{}, 6.0f);
    REQUIRE(scene.shield().charged());
}

namespace {

// Puts a tiny meteoroid, standing still, where the guns aim, fires, and runs
// the scene until it is hit: at Facile a tiny one hit simply vanishes.
void fireAtTinyMeteoroid(DebugScene& scene)
{
    Meteoroid target = makeMeteoroid(0, MeteoroidSize::Tiny, 91, scene.aimPoint());
    target.velocity = {};
    scene.meteoroidFieldForTests().clear();
    scene.meteoroidFieldForTests().add(target);
    DebugSceneInput click;
    click.fire = true;
    scene.update(click, 1.0f / 60.0f);
    const int before = scene.meteoroidField().destroyed();
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f,
        [&] { return scene.meteoroidField().destroyed() > before; }));
}

} // namespace

TEST_CASE("the score starts at zero, grows by a meteoroid's points when hit, and R sets it back")
{
    DebugScene scene;
    scene.setDifficulty(Difficulty::Easy);
    REQUIRE(scene.score().value() == 0);

    fireAtTinyMeteoroid(scene);
    REQUIRE(scene.shipInsideDefence());
    REQUIRE(scene.score().value() == pointsFor(MeteoroidSize::Tiny));

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.score().value() == 0);
}

TEST_CASE("out of the defence sphere a meteoroid hit scores half")
{
    DebugScene scene;
    scene.setDifficulty(Difficulty::Easy);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (float passed = 0.0f; passed < 8.0f; passed += 1.0f / 60.0f) {
        scene.update(forward, 1.0f / 60.0f);
        scene.meteoroidFieldForTests().clear();
    }
    REQUIRE_FALSE(scene.shipInsideDefence());

    fireAtTinyMeteoroid(scene);
    REQUIRE(scene.score().value() == pointsFor(MeteoroidSize::Tiny) / 2);
}

namespace {

// Turns the player by `radians` to the right, at once.
void turnRight(DebugScene& scene, float radians)
{
    DebugSceneInput input;
    input.camera.lookRight = radians / FreeCamera::lookSensitivity;
    scene.update(input, 0.0f);
}

// Lets the scene run for `seconds`, a frame at a time, with no keys pressed.
void wait(DebugScene& scene, float seconds)
{
    const float frame = 1.0f / 60.0f;
    for (float passed = 0.0f; passed < seconds; passed += frame) {
        scene.update(DebugSceneInput{}, frame);
    }
}

} // namespace

TEST_CASE("four buoys wait round the start: left, right, above and behind")
{
    const DebugScene scene;
    const std::vector<Buoy>& buoys = scene.buoys().buoys();
    REQUIRE(buoys.size() == 4);
    const float d = DebugScene::buoyDistance;
    REQUIRE(buoys[0].position == Vec3{-d, 0.0f, 0.0f});
    REQUIRE(buoys[1].position == Vec3{d, 0.0f, 0.0f});
    REQUIRE(buoys[2].position == Vec3{0.0f, d, 0.0f});
    REQUIRE(buoys[3].position == Vec3{0.0f, 0.0f, d});
    REQUIRE(scene.buoys().spottedCount() == 0);
}

TEST_CASE("a buoy is found by keeping the reticle on it for a second")
{
    DebugScene scene;
    scene.meteoroidFieldForTests().clear();
    turnRight(scene, std::numbers::pi_v<float> / 2.0f); // towards +X

    wait(scene, 0.5f);
    REQUIRE(scene.buoys().spottedCount() == 0);
    REQUIRE(scene.buoys().buoys()[1].aimedSeconds > 0.0f);

    wait(scene, 0.6f);
    REQUIRE(scene.buoys().spottedCount() == 1);
    REQUIRE(scene.buoys().buoys()[1].spotted);
}

TEST_CASE("the buoys stand still while the scene's time is paused")
{
    DebugScene scene;
    DebugSceneInput pause;
    pause.togglePause = true;
    scene.update(pause, 0.0f);
    turnRight(scene, std::numbers::pi_v<float> / 2.0f);

    wait(scene, 2.0f);
    REQUIRE(scene.buoys().spottedCount() == 0);
    REQUIRE_THAT(scene.buoys().buoys()[1].spin, WithinAbs(0.0f, 1e-6));
}

TEST_CASE("R makes the buoys yellow again")
{
    DebugScene scene;
    turnRight(scene, std::numbers::pi_v<float> / 2.0f);
    wait(scene, 1.2f);
    REQUIRE(scene.buoys().spottedCount() == 1);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.buoys().spottedCount() == 0);
}

TEST_CASE("the trial objective counts the buoys found, and is reached with all four")
{
    DebugScene scene;
    Objective objective = scene.objective();
    REQUIRE(objective.name == "Guardati intorno");
    REQUIRE(objective.description == "Individua i 4 indicatori muovendo il mouse");
    REQUIRE(objective.done == 0);
    REQUIRE(objective.total == 4);
    REQUIRE_FALSE(objective.completed);

    scene.meteoroidFieldForTests().clear();
    turnRight(scene, std::numbers::pi_v<float> / 2.0f);
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 1);

    turnRight(scene, std::numbers::pi_v<float>); // towards -X
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 2);
}

namespace {

DebugSceneInput pressM()
{
    DebugSceneInput input;
    input.startTutorial = true;
    return input;
}

} // namespace

TEST_CASE("M starts the tutorial on Guardati intorno, with its four buoys")
{
    DebugScene scene;
    REQUIRE_FALSE(scene.missionDirector().has_value());

    scene.update(pressM(), 0.0f);
    REQUIRE(scene.missionDirector().has_value());
    REQUIRE(scene.objective().name == "Guardati intorno");
    REQUIRE(scene.objective().total == 4);
    REQUIRE(scene.buoys().buoys().size() == 4);
    REQUIRE(scene.meteoroids().empty());
}

TEST_CASE("in Guardati intorno the ship turns but does not move or fire, and no meteoroid comes")
{
    DebugScene scene;
    scene.update(pressM(), 0.0f);

    DebugSceneInput input;
    input.camera.forward = 1.0f;
    input.camera.right = 1.0f;
    input.camera.up = 1.0f;
    input.camera.lookRight = 100.0f;
    input.fire = true;
    for (int i = 0; i < 120; ++i) {
        scene.update(input, 1.0f / 60.0f);
    }
    REQUIRE(scene.camera().yaw() > 0.0f);
    REQUIRE_THAT(length(scene.camera().position()), WithinAbs(0.0f, 1e-5));
    REQUIRE(scene.lasers().inFlight().empty());

    wait(scene, 10.0f);
    REQUIRE(scene.meteoroids().empty());
}

TEST_CASE("buoys found in the tutorial move its counter on, and all four reach it")
{
    DebugScene scene;
    scene.update(pressM(), 0.0f);

    turnRight(scene, std::numbers::pi_v<float> / 2.0f); // +X
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 1);
    turnRight(scene, std::numbers::pi_v<float>);        // -X
    wait(scene, 1.2f);
    turnRight(scene, -std::numbers::pi_v<float> / 2.0f); // back to +Z, behind
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 3);

    // Above: look up.
    DebugSceneInput up;
    up.camera.lookUp = (std::numbers::pi_v<float> / 2.0f - 0.05f) / FreeCamera::lookSensitivity;
    scene.update(up, 0.0f);
    wait(scene, 1.2f);
    REQUIRE(scene.objective().done == 4);
    REQUIRE(scene.objective().completed);
}

TEST_CASE("R ends the tutorial and brings back the trial buoys")
{
    DebugScene scene;
    scene.update(pressM(), 0.0f);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE_FALSE(scene.missionDirector().has_value());
    REQUIRE(scene.buoys().buoys().size() == 4);

    // Without the tutorial the ship moves again.
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int i = 0; i < 60; ++i) {
        scene.update(forward, 1.0f / 60.0f);
    }
    REQUIRE(length(scene.camera().position()) > 1.0f);
}

TEST_CASE("a course of three rings waits ahead of the start, flown through in order")
{
    DebugScene scene;
    REQUIRE(scene.rings().size() == 3);
    REQUIRE(scene.rings().shown().size() == 1);

    // Straight ahead through the first ring.
    scene.meteoroidFieldForTests().clear();
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    for (int i = 0; i < 300 && scene.rings().passedCount() == 0; ++i) {
        scene.update(forward, 1.0f / 60.0f);
    }
    REQUIRE(scene.rings().passedCount() == 1);
    REQUIRE(scene.rings().shown().size() == 2);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.rings().passedCount() == 0);
}

TEST_CASE("a laser hitting a meteoroid makes an explosion, for its sound")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    REQUIRE(scene.flight().explosions() == 0);
    fireAtTinyMeteoroid(scene);
    // The frame of the hit: one explosion; the next, none.
    REQUIRE(scene.flight().explosions() == 1);
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    REQUIRE(scene.flight().explosions() == 0);
}

TEST_CASE("the ship destroyed makes an explosion; a meteoroid turned away by the shield does not")
{
    DebugScene scene;
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    const Vec3 shipAt = scene.shipPose().position;
    int explosions = 0;
    auto counting = [&](auto done) {
        return [&explosions, &scene, done] {
            explosions += scene.flight().explosions();
            return done();
        };
    };
    scene.meteoroidFieldForTests().clear();
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {0.0f, 0.0f, -12.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, counting([&] { return !scene.shield().charged(); })));
    REQUIRE(explosions == 0);

    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {12.0f, 0.0f, 0.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, counting([&] { return !scene.shipLife().alive(); })));
    REQUIRE(explosions == 1);
}

TEST_CASE("a buoy found is an indicator reached, for the ding, in the frame it turns green only")
{
    DebugScene scene;
    scene.meteoroidFieldForTests().clear();
    turnRight(scene, std::numbers::pi_v<float> / 2.0f); // towards +X
    int reached = 0;
    int framesReached = 0;
    for (int frame = 0; frame < 90; ++frame) {
        scene.update(DebugSceneInput{}, 1.0f / 60.0f);
        reached += scene.flight().indicatorsReached();
        framesReached += scene.flight().indicatorsReached() > 0 ? 1 : 0;
    }
    REQUIRE(scene.buoys().spottedCount() == 1);
    REQUIRE(reached == 1);
    REQUIRE(framesReached == 1);
}

TEST_CASE("a ring flown through is an indicator reached, for the ding")
{
    DebugScene scene;
    scene.meteoroidFieldForTests().clear();
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    int reached = 0;
    for (int i = 0; i < 300 && scene.rings().passedCount() == 0; ++i) {
        scene.update(forward, 1.0f / 60.0f);
        reached += scene.flight().indicatorsReached();
    }
    REQUIRE(scene.rings().passedCount() == 1);
    REQUIRE(reached == 1);
}

TEST_CASE("three aliens wait to the left of the rings; the lasers hit the first, and R makes them yellow again")
{
    DebugScene scene;
    REQUIRE(scene.aliens().size() == 3);
    REQUIRE(scene.aliens().shown().size() == 1);
    for (const AlienTarget& alien : scene.aliens().shown()) {
        REQUIRE(alien.position.x < 0.0f);
        REQUIRE(alien.position.z < 0.0f);
    }

    // Turn to the first and fire.
    scene.meteoroidFieldForTests().clear();
    const Vec3 first = scene.aliens().next()->position;
    const Vec3 to = normalized(first - scene.camera().position());
    DebugSceneInput look;
    look.camera.lookRight = std::atan2(to.x, -to.z) / FreeCamera::lookSensitivity;
    look.camera.lookUp = std::asin(to.y) / FreeCamera::lookSensitivity;
    scene.update(look, 0.0f);
    DebugSceneInput fire;
    fire.fire = true;
    int reached = 0;
    for (int i = 0; i < 60 && scene.aliens().hitCount() == 0; ++i) {
        scene.update(fire, 1.0f / 60.0f);
        reached += scene.flight().indicatorsReached();
    }
    REQUIRE(scene.aliens().hitCount() == 1);
    REQUIRE(reached == 1);

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.aliens().hitCount() == 0);
}

TEST_CASE("a shield recharge waits ahead; flying into it fills a spent shield, and R puts it back")
{
    DebugScene scene;
    REQUIRE(scene.bonuses().items().size() == 1);
    const Bonus waiting = scene.bonuses().items().front();
    REQUIRE(waiting.kind == BonusKind::ShieldRecharge);
    REQUIRE(waiting.position.z < 0.0f);

    // Spend the shield with a knock.
    scene.update(DebugSceneInput{}, 1.0f / 60.0f);
    const Vec3 shipAt = scene.shipPose().position;
    scene.meteoroidFieldForTests().clear();
    scene.meteoroidFieldForTests().add(thrownAt(shipAt, {12.0f, 0.0f, 0.0f}, MeteoroidSize::Normal));
    REQUIRE(runUntil(scene, DebugSceneInput{}, 2.0f, [&] { return !scene.shield().charged(); }));
    scene.meteoroidFieldForTests().clear();

    // Turn to the bonus and fly into it.
    const Vec3 to = normalized(waiting.position - scene.camera().position());
    DebugSceneInput look;
    float turn = std::atan2(to.x, -to.z) - scene.camera().yaw();
    turn = std::remainder(turn, 2.0f * std::numbers::pi_v<float>);
    look.camera.lookRight = turn / FreeCamera::lookSensitivity;
    look.camera.lookUp = (std::asin(to.y) - scene.camera().pitch()) / FreeCamera::lookSensitivity;
    scene.update(look, 0.0f);
    DebugSceneInput forward;
    forward.camera.forward = 1.0f;
    int taken = 0;
    REQUIRE(runUntil(scene, forward, 5.0f, [&] {
        taken += scene.flight().bonusesTaken();
        return scene.bonuses().items().empty();
    }));
    REQUIRE(taken == 1);
    REQUIRE(scene.shield().charged());

    DebugSceneInput reset;
    reset.reset = true;
    scene.update(reset, 0.0f);
    REQUIRE(scene.bonuses().items().size() == 1);
}
