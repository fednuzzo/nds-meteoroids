#pragma once

#include "debug_toggles.h"
#include "difficulty.h"
#include "flight.h"
#include "menu.h"
#include "mission.h"
#include "objective_panel.h"
#include "pause_menu.h"
#include "scene_clock.h"

#include <optional>
#include <vector>

// What the player does in the debug scene in one frame.
struct DebugSceneInput {
    CameraInput camera;
    bool toggleMouse = false;        // Tab: capture or release the mouse
    bool togglePause = false;        // Space: pause or resume the scene's time
    bool toggleSlowMotion = false;   // T: slow motion on or off
    bool stepFrame = false;          // N: one frame on, while paused
    bool reset = false;              // R: camera and time as they started
    bool fire = false;               // left click: a pair of lasers
    bool startTutorial = false;      // M: the tutorial, from its first micro mission
    MenuInput menu;                  // Esc, arrows and Enter: the menus
};

// What the debug scene asks of the game after a frame.
enum class DebugSceneRequest {
    None,        // stay in the debug scene
    BackToTitle, // "Torna al titolo" was chosen in the pause menu
    OpenOptions, // "Opzioni" was chosen: the game opens the options over
                 // the scene, and the pause menu stays open under them
};

// The debug scene: the test bench where game elements are placed and tried
// one at a time, before they enter the main flow of the game.
// Plain C++: no raylib here, so it can be tested without a window.
// How it looks is drawn in src/view/debug_scene_view.
//
// The player is a free camera that flies freely round the defence sphere,
// the one the meteoroids cross, but cannot leave the much larger exploration
// sphere round it. The
// scene has its own clock, which the elements under test will follow; the
// camera follows real time, so it moves even while the scene is paused.
//
// Esc opens the pause menu. While it is open the scene stands still: its
// time does not run, the camera does not move and the keys of the test
// tools do nothing. The pause of Space is a separate thing: closing the menu
// leaves it as it was. "Opzioni" in the pause menu asks the game to open
// its options (src/game/options_screen); the scene shows what they say.
class DebugScene {
public:
    static constexpr const char* labelText = "SCENA DI DEBUG";

    // The flight's measures (src/game/flight), as the debug scene names them.
    static constexpr float explorationRadius = Flight::explorationRadius;
    static constexpr float sunDistance = Flight::sunDistance;
    static constexpr float sunRadius = Flight::sunRadius;
    static constexpr float distantStarRadius = Flight::distantStarRadius;
    static constexpr float nearestDrawn = Flight::nearestDrawn;
    static constexpr float farthestDrawn = Flight::farthestDrawn;
    static constexpr int distantStarCount = Flight::distantStarCount;
    static constexpr unsigned int distantStarSeed = Flight::distantStarSeed;
    static constexpr unsigned int planetSystemSeed = Flight::planetSystemSeed;
    // How far from the centre the four buoys under test wait.
    static constexpr float buoyDistance = 30.0f;

    // A scene with everything shown.
    DebugScene();
    // A scene starting with the options given, such as the saved ones.
    explicit DebugScene(const DebugToggles& options);

    // Advances the scene by `seconds` of real time with this frame's input,
    // and says whether the player asked to go back to the title.
    DebugSceneRequest update(const DebugSceneInput& input, float seconds);

    // Puts the scene back as it was on entering: camera at the centre with
    // its first gaze, normal time from zero, the four trial buoys, no
    // tutorial. The options (what is shown) and the mouse stay as they are.
    void reset();

    // Everything that happens in space: the ship, the sky, the meteoroids…
    const Flight& flight() const;

    // What the scene shows of the flight, as the flight says it.
    const FreeCamera& camera() const;
    const BoundsSphere& bounds() const;
    const BoundsSphere& exploration() const;
    float edgeWarning() const;
    const SceneClock& clock() const;
    const DebugToggles& toggles() const;
    const std::vector<DistantStar>& distantStars() const;
    const SceneLight& light() const;
    const std::vector<SystemPlanet>& planets() const;
    std::vector<PlanetPose> planetPoses() const;
    const std::vector<PlanetParticles>& planetParticles() const;
    const PauseMenu& pauseMenu() const;
    const ShipModel& ship() const;
    ShipPose shipPose() const;
    ViewPoint viewPoint() const;
    Vec3 shipVelocity() const;
    Vec3 aimPoint() const;
    const Lasers& lasers() const;
    const std::vector<Meteoroid>& meteoroids() const;
    const MeteoroidField& meteoroidField() const;
    const Shield& shield() const;
    const ShipLife& shipLife() const;
    bool shipInsideDefence() const;
    const Score& score() const;
    // The tutorial's buoys under test: four of them round the start, to the
    // left, to the right, above and behind, found by keeping the reticle on
    // each for a second. They follow the scene's time; R makes them yellow
    // again.
    const Buoys& buoys() const;
    // The rings under test: a course of three ahead of the start, one ahead,
    // one to the side and one higher up, flown through in order. R makes
    // them yellow again.
    const RingCourse& rings() const;
    // The aliens under test: three to the left of the rings, well apart from
    // each other, hit with the lasers in order. R makes them yellow again.
    const AlienCourse& aliens() const;
    // The bonus under test: a shield recharge ahead of the start and below
    // the rings, taken by flying into it. R puts it back.
    const Bonuses& bonuses() const;
    // What the objectives' panel shows: the objective of the micro mission
    // under way while the tutorial runs; otherwise a trial one, find the
    // four buoys, counted as they are found, reached when all four are.
    Objective objective() const;
    // The meteoroids, to be moved about by the tests: never by the game.
    MeteoroidField& meteoroidFieldForTests();

    // Starts the tutorial (M): the scene as on entering, no meteoroids, the
    // buoys of its first micro mission, whose rules hold from now on (for
    // "Guardati intorno": the ship only looks round, it neither moves nor
    // fires, and no meteoroid comes). R ends it.
    void startTutorial();
    // The mission under way, if any.
    const std::optional<MissionDirector>& missionDirector() const;

    // The options say what the scene shows; they belong to the game, which
    // hands them over whenever they change.
    void setToggles(const DebugToggles& toggles);
    // The level of difficulty, also the game's: it says how many times a
    // meteoroid that is hit breaks apart.
    void setDifficulty(Difficulty difficulty);
    Difficulty difficulty() const;

    // While the mouse is captured it turns the camera; once released it is
    // free to leave the window, and the camera does not turn. The mouse is
    // always free while the pause menu is open.
    bool isMouseCaptured() const;

private:
    // Where the four buoys under test wait, round the centre.
    static std::vector<Vec3> buoyPositions(Vec3 centre);
    // The course of rings under test, round the centre.
    static std::vector<RingGate> ringCourse(Vec3 centre);
    // Where the aliens under test wait, round the centre.
    static std::vector<Vec3> alienPositions(Vec3 centre);
    // Where the bonus under test waits, round the centre.
    static Vec3 bonusPosition(Vec3 centre);

    Flight flight_;
    SceneClock clock_;
    DebugToggles toggles_;
    Difficulty difficulty_ = Difficulty::Normal;
    bool mouseCaptured_ = true; // as Tab left it
    PauseMenu pauseMenu_;
};
