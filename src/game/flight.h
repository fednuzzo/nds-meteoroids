#pragma once

#include "aim.h"
#include "alien_target.h"
#include "bonus.h"
#include "bounds_sphere.h"
#include "buoy.h"
#include "difficulty.h"
#include "distant_stars.h"
#include "free_camera.h"
#include "lasers.h"
#include "meteoroid_field.h"
#include "mission.h"
#include "mission_notice.h"
#include "objective_panel.h"
#include "planet.h"
#include "planet_particles.h"
#include "planet_system.h"
#include "ring_gate.h"
#include "score.h"
#include "shield.h"
#include "ship_bank.h"
#include "ship_life.h"
#include "ship_model.h"
#include "ship_motion.h"
#include "ship_view_point.h"
#include "sun_light.h"
#include "wind.h"

#include <optional>
#include <vector>

// What the player does with the ship in one frame.
struct FlightInput {
    CameraInput camera; // moving and looking round
    bool fire = false;  // a pair of lasers
};

// The flight: everything that happens in space, the same in the debug scene
// and in a mission (NDS-METEOR-72). The ship flown by the player, the
// defence sphere it guards and the exploration sphere it cannot leave, the
// sky (stars, sun, planets), the lasers, the meteoroids, the shield, the
// score, the buoys, and the mission under way, if any, whose rules say what
// the player may do.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/flight_view.
//
// It has two kinds of time: the ship turns and moves in real time, while
// everything else follows the scene's time, which the debug scene can stop
// or slow down (ADR-7) and a mission runs as real time.
class Flight {
public:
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
    // The rock of the tutorial's first meteoroid.
    static constexpr unsigned int firstMeteoroidSeed = 2084;
    // The rock of the meteoroid of the shield drill.
    static constexpr unsigned int drillMeteoroidSeed = 2086;

    // Moves everything on: the ship by `realSeconds` (turning, moving,
    // firing, as far as the mission's rules allow, and only while it is
    // there), everything else by `sceneSeconds`, at `difficulty`.
    void update(float realSeconds, float sceneSeconds, const FlightInput& input,
        Difficulty difficulty);

    // Back to the start: the ship at the centre with its first gaze, no
    // lasers, no meteoroids, the shield charged, the score at zero, no
    // mission and no buoys, the scene's time at zero.
    void reset();

    // Starts `mission`, from its first micro mission, whose buoys come on
    // the stage and whose rules hold from now on.
    void startMission(Mission mission);
    // Buoys waiting at `positions` (none found yet).
    void setBuoys(const std::vector<Vec3>& positions);
    // A course of rings to fly through in order (none passed yet).
    void setRings(const std::vector<RingGate>& gates);
    // A row of aliens to hit in order (none hit yet).
    void setAliens(const std::vector<Vec3>& positions);
    // Puts a bonus in the scene, to be taken by flying into it.
    void addBonus(Bonus bonus);

    // The mission under way, if any.
    const std::optional<MissionDirector>& missionDirector() const;
    // "Missione aggiornata!": it starts whenever a micro mission does,
    // the first one too, and runs in real time (src/game/mission_notice).
    const MissionNotice& missionNotice() const;
    // Whether the defence sphere is to be shown as a grid: in the micro
    // missions that show it.
    bool showsDefenceSphere() const;
    // Where the tutorial's slow meteoroids still whole are: each is a
    // target the player is pointed to, in yellow.
    std::vector<Vec3> slowMeteoroids() const;
    // What the player may do now: the rules of the micro mission under way,
    // or everything.
    MissionRules rules() const;

    // How much of the scene's time has passed since the start.
    float elapsedSeconds() const;
    // How many pairs of lasers the ship fired in the last update (0 or 1):
    // the game plays the shot's sound for each (src/game/laser_sound).
    int shotsFired() const;
    // How many explosions there were in the last update: one for each
    // meteoroid a laser hit and one for the ship destroyed. The game plays
    // the explosion's sound for them (src/game/explosion_sound).
    int explosions() const;
    // How many indicators were reached in the last update: buoys found,
    // rings flown through and aliens hit. The game plays a ding for them
    // (src/game/objective_sound).
    int indicatorsReached() const;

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
    const std::vector<DistantStar>& distantStars() const;
    // The light of the scene: where the sun is, its colour and strength.
    const SceneLight& light() const;
    const std::vector<SystemPlanet>& planets() const;
    // Where each planet is at this moment of the scene's time.
    std::vector<PlanetPose> planetPoses() const;
    const std::vector<PlanetParticles>& planetParticles() const;
    // The player's ship: where the player is, pointing where the player
    // looks, leaning as it turns and as it goes forward or back.
    const ShipModel& ship() const;
    ShipPose shipPose() const;
    // The view from just above and behind the ship's top, upright.
    ViewPoint viewPoint() const;
    Vec3 shipVelocity() const;
    // The wind: the streaks of fine dust that stream past the eye as the
    // ship moves (src/game/wind). None while it stands still.
    std::vector<WindStreak> windStreaks() const;
    // Where the ship's guns are aiming: the point the reticle marks.
    Vec3 aimPoint() const;
    const Lasers& lasers() const;
    const std::vector<Meteoroid>& meteoroids() const;
    const MeteoroidField& meteoroidField() const;
    const Shield& shield() const;
    const ShipLife& shipLife() const;
    bool shipInsideDefence() const;
    const Score& score() const;
    const Buoys& buoys() const;
    // The rings to fly through: passed ones green, the next one yellow.
    const RingCourse& rings() const;
    // The aliens to hit: hit ones green, the next one yellow.
    const AlienCourse& aliens() const;
    // The bonuses waiting to be taken (src/game/bonus).
    const Bonuses& bonuses() const;
    // How many bonuses the ship took in the last update: a ding each.
    int bonusesTaken() const;
    // The meteoroids, to be moved about by the tests: never by the game.
    MeteoroidField& meteoroidFieldForTests();

private:
    static SceneLight sceneLight(Vec3 centre);
    // Where the player looks on entering, as a direction from the centre:
    // the Earth starts there, ahead and a little to the left and below.
    static Vec3 firstGaze();
    void steerShip(const FlightInput& input, float seconds, const MissionRules& rules);
    // Says whether the shield turned a meteoroid away in this step.
    bool guardShip(float sceneSeconds, Difficulty difficulty);
    // The shield drill of "Lo scudo": a meteoroid born ahead of the ship,
    // heading straight for it.
    void launchDrillMeteoroid();
    // Moves the drill on: a knock on the shield, a recharge taken, a
    // meteoroid that went by. Says how many of its steps were reached.
    int stepShieldDrill(bool shieldKnocked, int bonusesTaken);
    // Moves on "Fuori dalla sfera di difesa": once out through its ring,
    // the ship back inside the defence sphere. Says whether that was reached.
    bool stepLeaveAndReturn();
    std::vector<PlanetPlan> planetPlans() const;
    // Puts the micro mission under way on the stage: its buoys.
    void stageMicroMission();

    FreeCamera camera_;
    BoundsSphere bounds_; // centred on the centre of the scene
    BoundsSphere exploration_{bounds_.centre, explorationRadius};
    // Made once, round the centre of the scene; they never move.
    std::vector<DistantStar> distantStars_ = makeDistantStars(
        bounds_.centre, distantStarRadius, distantStarCount, distantStarSeed);
    SceneLight light_ = sceneLight(bounds_.centre);
    std::vector<SystemPlanet> planets_ = makePlanetSystem(bounds_.centre, planetSystemSeed,
        firstGaze());
    std::vector<PlanetParticles> planetParticles_ = makePlanetParticles(
        planetPlans(), planetSystemSeed);
    std::vector<Vec3> windMotes_ = makeWindMotes(wind::moteCount, wind::reach, wind::seed);
    ShipModel ship_ = makeShipModel();
    ShipBank bank_;       // follows real time, like the camera
    ShipMotion motion_;   // so does the ship's speed
    Lasers lasers_;       // these follow the scene's time
    MeteoroidField meteoroidField_; // follows the scene's time
    Shield shield_;                 // so does the shield
    ShipLife shipLife_;             // and whether the ship is there
    Score score_;
    Buoys buoys_;                               // follow the scene's time
    RingCourse rings_;                          // passed by the ship's moves
    AlienCourse aliens_;                        // hit by the lasers
    Bonuses bonuses_;                           // taken by flying into them
    // Where the shield drill of "Lo scudo" is, if it is under way.
    enum class DrillStage { None, Incoming, RechargeOut, Done };
    DrillStage drill_ = DrillStage::None;
    int drillMeteoroidId_ = 0;                  // the one heading for the ship
    bool awaitingReturn_ = false;               // out through the ring, not back yet
    int bonusesTaken_ = 0;                      // in the last update
    std::optional<MissionDirector> mission_;    // the mission, once started
    MissionNotice notice_;                      // of each new micro mission
    float elapsed_ = 0.0f;                      // the scene's time so far
    int shotsFired_ = 0;                        // in the last update
    int explosions_ = 0;                        // in the last update
    int indicatorsReached_ = 0;                 // in the last update
};
