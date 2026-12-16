#pragma once

#include "aim.h"
#include "bounds_sphere.h"
#include "buoy.h"
#include "debug_toggles.h"
#include "difficulty.h"
#include "distant_stars.h"
#include "free_camera.h"
#include "lasers.h"
#include "meteoroid_field.h"
#include "objective_panel.h"
#include "menu.h"
#include "mission.h"
#include "pause_menu.h"
#include "planet.h"
#include "planet_particles.h"
#include "planet_system.h"
#include "scene_clock.h"
#include "score.h"
#include "shield.h"
#include "ship_life.h"
#include "ship_bank.h"
#include "ship_motion.h"
#include "ship_model.h"
#include "ship_view_point.h"
#include "sun_light.h"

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

    // How far from the centre the ship can fly: four times the radius of
    // the defence sphere.
    static constexpr float explorationRadius = 200.0f;

    // The sky, from near to far: the defence sphere (radius 50), the
    // exploration sphere (radius 200), then the backdrop: the planets
    // (their centres between 480 and 1320, see src/game/planet_system),
    // the sun, and the stars beyond them all. The sun is the only light of
    // the scene (ADR-12).
    static constexpr float sunDistance = 1800.0f;
    static constexpr float sunRadius = 56.0f;
    // Stars far beyond the sun, always the same ones.
    static constexpr float distantStarRadius = 3200.0f;
    // How near and how far the scene is drawn: nearer than the ship's own
    // hull to the eye is never needed, and the farthest stars, seen from
    // the edge of the exploration sphere, are well within reach.
    static constexpr float nearestDrawn = 0.1f;
    static constexpr float farthestDrawn = 5000.0f;
    static constexpr int distantStarCount = 700;
    static constexpr unsigned int distantStarSeed = 2026;
    // The small system of planets round the centre, always the same one.
    static constexpr unsigned int planetSystemSeed = 2027;
    // How far from the centre the four buoys under test wait.
    static constexpr float buoyDistance = 30.0f;

    // A scene with everything shown.
    DebugScene() = default;
    // A scene starting with the options given, such as the saved ones.
    explicit DebugScene(const DebugToggles& options);

    // Advances the scene by `seconds` of real time with this frame's input,
    // and says whether the player asked to go back to the title.
    DebugSceneRequest update(const DebugSceneInput& input, float seconds);

    // Puts the scene back as it was on entering: camera at the centre with
    // its first gaze, normal time from zero. The options (what is shown) and
    // the mouse stay as they are.
    void reset();

    const FreeCamera& camera() const;
    // The defence sphere: the meteoroids cross it, and the lasers reach as
    // far as four times its radius.
    const BoundsSphere& bounds() const;
    // The exploration sphere, round the defence sphere: the ship cannot
    // leave it, and its edge warns as the ship gets near.
    const BoundsSphere& exploration() const;
    // How strongly the edge of the exploration sphere warns now: 0 far
    // from it, 1 on it.
    float edgeWarning() const;
    const SceneClock& clock() const;
    const DebugToggles& toggles() const;
    const std::vector<DistantStar>& distantStars() const;
    // The light of the scene: where the sun is, its colour and strength.
    const SceneLight& light() const;
    // The planets in the sky, between the defence sphere and the sun.
    const std::vector<SystemPlanet>& planets() const;
    // Where each planet is at this moment of the scene's time, and how far
    // it has turned on itself: they stop when the time stops, and R takes
    // them back to the start.
    std::vector<PlanetPose> planetPoses() const;
    // The clouds and rings of the planets, one entry for each planet.
    const std::vector<PlanetParticles>& planetParticles() const;
    const PauseMenu& pauseMenu() const;
    // The player's ship: where the player is, pointing where the player
    // looks, leaning as it turns and as it goes forward or back. The view is
    // from just above and behind its top, and stays upright.
    const ShipModel& ship() const;
    ShipPose shipPose() const;
    ViewPoint viewPoint() const;
    // How fast and which way the ship is moving, in units per second.
    Vec3 shipVelocity() const;
    // Where the ship's guns are aiming: the point the reticle marks.
    Vec3 aimPoint() const;
    // The lasers flying: they follow the scene's time, like the planets.
    const Lasers& lasers() const;
    // The meteoroids flying through the sphere, how many have got past and
    // how many the lasers have destroyed.
    const std::vector<Meteoroid>& meteoroids() const;
    const MeteoroidField& meteoroidField() const;
    // The ship's shield: it charges with the scene's time, as fast as the
    // level of difficulty says; R charges it fully.
    const Shield& shield() const;
    // Whether the ship is there: without its shield, a meteoroid that
    // touches it destroys it, and it comes back at the centre once the
    // space round it is clear. R brings it back at once.
    const ShipLife& shipLife() const;
    // Whether the ship is inside the defence sphere, where its shield charges.
    bool shipInsideDefence() const;
    // The score: the points of every meteoroid the lasers hit, half of them
    // while the ship is out of the defence sphere. R sets it back to zero.
    const Score& score() const;
    // The tutorial's buoys under test: four of them round the start, to the
    // left, to the right, above and behind, found by keeping the reticle on
    // each for a second. They follow the scene's time; R makes them yellow
    // again.
    const Buoys& buoys() const;
    // What the objectives' panel shows: the objective of the micro mission
    // under way while the tutorial runs; otherwise a trial one, find the
    // four buoys, counted as they are found, reached when all four are.
    Objective objective() const;

    // Starts the tutorial (M): the scene as on entering, no meteoroids, the
    // buoys of its first micro mission, whose rules hold from now on (for
    // "Guardati intorno": the ship only looks round, it neither moves nor
    // fires, and no meteoroid comes). R ends it.
    void startTutorial();
    // The mission under way, if any.
    const std::optional<MissionDirector>& missionDirector() const;
    // The meteoroids, to be moved about by the tests: never by the game.
    MeteoroidField& meteoroidFieldForTests();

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
    // The scene's light, with the sun at its place round `centre`.
    static SceneLight sceneLight(Vec3 centre);
    // Where the player looks on entering, as a direction from the centre:
    // the Earth starts there, ahead and a little to the left and below,
    // clear of the info panel in the top-left corner.
    static Vec3 firstGaze();
    // The player's steering of this frame: turning, moving, firing, as far
    // as `rules` allow.
    void steerShip(const DebugSceneInput& input, float seconds, const MissionRules& rules);
    // What the player may do now: the rules of the micro mission under way,
    // or everything.
    MissionRules rules() const;
    // Puts the micro mission under way on the stage: its buoys.
    void stageMicroMission();
    // The shield, and the hull when the shield is spent, against the meteoroids.
    void guardShip(float sceneSeconds);
    // What each planet of the sky is, without its spheres.
    std::vector<PlanetPlan> planetPlans() const;
    // Where the four buoys under test wait, round the centre.
    static std::vector<Vec3> buoyPositions(Vec3 centre);

    FreeCamera camera_;
    BoundsSphere bounds_; // centred on the centre of the scene
    BoundsSphere exploration_{bounds_.centre, explorationRadius};
    SceneClock clock_;
    DebugToggles toggles_;
    Difficulty difficulty_ = Difficulty::Normal;
    // Made once, round the centre of the scene; they never move.
    std::vector<DistantStar> distantStars_ = makeDistantStars(
        bounds_.centre, distantStarRadius, distantStarCount, distantStarSeed);
    SceneLight light_ = sceneLight(bounds_.centre);
    std::vector<SystemPlanet> planets_ = makePlanetSystem(bounds_.centre, planetSystemSeed,
        firstGaze());
    std::vector<PlanetParticles> planetParticles_ = makePlanetParticles(
        planetPlans(), planetSystemSeed);
    ShipModel ship_ = makeShipModel();
    ShipBank bank_;       // follows real time, like the camera
    ShipMotion motion_;   // so does the ship's speed
    Lasers lasers_;       // these follow the scene's time
    MeteoroidField meteoroidField_; // follows the scene's time
    Shield shield_;                 // so does the shield
    ShipLife shipLife_;             // and whether the ship is there
    Score score_;
    Buoys buoys_{buoyPositions(bounds_.centre)}; // follow the scene's time
    std::optional<MissionDirector> mission_;     // the tutorial, once started
    bool mouseCaptured_ = true; // as Tab left it
    PauseMenu pauseMenu_;
};
