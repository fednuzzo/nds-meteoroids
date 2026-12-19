#pragma once

#include "aim.h"
#include "alien_target.h"
#include "bonus.h"
#include "bounds_sphere.h"
#include "buoy.h"
#include "defence_corridor.h"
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
#include "space_map.h"
#include "sun_glare.h"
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
// the player may do. Where it happens, the spheres, the sky and what is
// found there, is the map's (src/game/space_map).
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/flight_view.
//
// It has two kinds of time: the ship turns and moves in real time, while
// everything else follows the scene's time, which the debug scene can stop
// or slow down (ADR-7) and a mission runs as real time.
class Flight {
public:
    // How near the scene is drawn: nearer than the ship's own hull to the
    // eye is never needed. How far is the map's.
    static constexpr float nearestDrawn = 0.1f;
    // The backdrop (the sky and the world to defend) is drawn on its own,
    // from this far on: nothing of it ever comes nearer to the ship, and so
    // far-away things keep their depth.
    static constexpr float nearestBackdrop = 50.0f;
    // The rock of the tutorial's first meteoroid.
    static constexpr unsigned int firstMeteoroidSeed = 2084;
    // The rock of the meteoroid of the shield drill.
    static constexpr unsigned int drillMeteoroidSeed = 2086;
    // How fast a hard meteoroid throws the ship off when it meets its shield.
    static constexpr float knockSpeed = 24.0f;

    // A flight in `map`, whose stars and planets are made now: the ship at
    // its centre, and everything the map holds in its place.
    explicit Flight(SpaceMap map);

    // Where this flight happens.
    const SpaceMap& map() const;

    // Moves everything on: the ship by `realSeconds` (turning, moving,
    // firing, as far as the mission's rules allow, and only while it is
    // there), everything else by `sceneSeconds`, at `difficulty`.
    void update(float realSeconds, float sceneSeconds, const FlightInput& input,
        Difficulty difficulty);

    // Back to the start: the ship at the centre with its first gaze, no
    // lasers, no meteoroids, the shield charged, the score at zero, no
    // mission, the scene's time at zero, and what the map holds back in its
    // place.
    void reset();

    // Starts `mission`, from its first micro mission, whose buoys come on
    // the stage and whose rules hold from now on.
    void startMission(Mission mission);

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
    // How many times a laser hit a hard meteoroid without breaking it in the
    // last update: a quieter explosion (src/game/explosion_sound).
    int dents() const;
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
    // How much the sun dazzles now, from 0 to 1 (src/game/sun_glare): it
    // follows real time, as the eye does.
    float sunGlare() const;
    const std::vector<SystemPlanet>& planets() const;
    // The world to defend, as far as it can be seen, for the drawing to keep
    // (src/game/defended_world); nothing in a map without one. Made when
    // asked for, as it takes a while.
    std::optional<WorldGround> makeWorld() const;
    // The blasts on the ground of that world still to be seen, and every
    // crater dug in it so far, one for each meteoroid that fell on it
    // (src/game/world_fall).
    const std::vector<WorldImpact>& impacts() const;
    const std::vector<WorldCrater>& craters() const;
    // The radius of the largest meteoroid that hit that ground in the last
    // update, if any did: the game plays a far explosion for it
    // (src/game/explosion_sound).
    std::optional<float> largestLanding() const;
    // Where each planet is at this moment of the scene's time.
    std::vector<PlanetPose> planetPoses() const;
    const std::vector<PlanetParticles>& planetParticles() const;
    // The player's ship: where the player is, pointing where the player
    // looks, leaning as it turns and as it goes forward or back.
    const ShipModel& ship() const;
    ShipPose shipPose() const;
    // The view from behind and above the ship, upright.
    ViewPoint viewPoint() const;
    Vec3 shipVelocity() const;
    // The wind: the streaks of fine dust that stream past the eye as the
    // ship moves (src/game/wind). None while it stands still.
    std::vector<WindStreak> windStreaks() const;
    // Where the ship's guns are aiming: the point the reticle marks.
    Vec3 aimPoint() const;
    // Where they fire: where the reticle is seen to be, as far as what it
    // covers (src/game/aim).
    Vec3 firingPoint() const;
    const Lasers& lasers() const;
    const std::vector<Meteoroid>& meteoroids() const;
    const MeteoroidField& meteoroidField() const;
    const Shield& shield() const;
    const ShipLife& shipLife() const;
    // Whether the ship is in the defence area: the map's corridor, if it has
    // one, else the defence sphere.
    bool shipInsideDefence() const;
    // How clearly the map's corridor shows now, from 0 to 1: while there are
    // meteoroids still to come down it.
    float corridorStrength() const;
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
    // The planets of the map's sky: its own, or a small system of them.
    static std::vector<SystemPlanet> makeSkyOf(const SpaceMap& map);
    // The map's sun as the light of the scene.
    static SceneLight sceneLight(const SpaceMap& map);
    // Puts what the map holds in its place: buoys, rings, aliens, bonuses.
    void stageMap();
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
    // How much the sun should dazzle, for where the player looks and what
    // stands before it: planets, meteoroids, the ship's own hull.
    float wantedGlare() const;
    // Where the ship can come back now, if anywhere: the centre, once no
    // meteoroid is near. In a map with a corridor, whose largest meteoroids
    // keep the centre busy for long, the nearest clear place along it.
    std::optional<Vec3> returnPlace() const;
    // Moves the blasts on, and adds those of the meteoroids just landed.
    void updateImpacts(float sceneSeconds);
    // Whether any meteoroid in flight has not got past yet.
    bool meteoroidsComing() const;
    // Puts the micro mission under way on the stage: its buoys.
    void stageMicroMission();

    SpaceMap map_;
    FreeCamera camera_;
    BoundsSphere bounds_ = map_.defence;
    BoundsSphere exploration_{bounds_.centre, map_.explorationRadius};
    // Made once, round the centre of the scene; they never move.
    std::vector<DistantStar> distantStars_ = makeDistantStars(
        bounds_.centre, map_.distantStarRadius, map_.distantStarCount, map_.distantStarSeed);
    SceneLight light_ = sceneLight(map_);
    std::vector<SystemPlanet> planets_ = makeSkyOf(map_);
    std::vector<PlanetParticles> planetParticles_ = makePlanetParticles(
        planetPlans(), map_.planetSystemSeed);
    std::vector<Vec3> windMotes_ = makeWindMotes(wind::moteCount, wind::reach, wind::seed);
    ShipModel ship_ = makeShipModel();
    SunGlare glare_;      // follows real time
    CorridorSignal signal_; // follows the scene's time
    ShipBank bank_;       // follows real time, like the camera
    ShipMotion motion_;   // so does the ship's speed
    Lasers lasers_;       // these follow the scene's time
    MeteoroidField meteoroidField_; // follows the scene's time
    std::vector<WorldImpact> impacts_;  // so do the blasts on the ground
    std::vector<WorldCrater> craters_;
    std::optional<float> largestLanding_; // in the last update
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
