#pragma once

#include "difficulty.h"
#include "objective_panel.h"
#include "ring_gate.h"
#include "vec3.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The missions of the campaign and the director that runs them (Federico's
// decisions, NDS-METEOR-67). A mission is a sequence of micro missions; each
// has a name, what to do, a counter, its own rules and what it puts on the
// stage. Reached, a micro mission says "Completato" for a couple of seconds,
// then the next one starts.
// Plain C++: no raylib here, so it can be tested without a window.

namespace mission {
// How long "Completato" shows before the next micro mission starts.
constexpr float completedSeconds = 2.0f;
} // namespace mission

// What the player may do, and what comes, during a micro mission.
struct MissionRules {
    bool canMove = true;    // W/S, A/D, E/Q move the ship; looking round always works
    bool canFire = true;    // a left click fires
    bool meteoroids = true; // meteoroids are born and fly
};

struct MicroMission {
    std::string name;         // "Guardati intorno"
    std::string description;  // "Individua i 4 indicatori muovendo il mouse"
    std::string counterLabel; // "Indicatori individuati"
    // The indicators it puts on the stage: buoys to find, rings to fly
    // through and aliens to hit, these last two in order. Its objective is
    // to reach them all, so the counter goes up to their number.
    std::vector<Vec3> buoyPositions;
    std::vector<RingGate> rings;
    std::vector<Vec3> aliens;
    // A large slow meteoroid that shows this far ahead of the ship when the
    // micro mission starts, if any, and how many hits it takes to destroy
    // it and all its pieces: each one counts as reached.
    std::optional<float> slowMeteoroidAhead;
    int meteoroidHits = 0;
    // The shield drill: a meteoroid heads for the ship, the shield turns it
    // away (a first step), then a shield recharge shows ahead, and taking it
    // is the second.
    bool shieldDrill = false;
    // Leaving and coming back: a ring out of the defence sphere to fly
    // through (a first step), then back inside it (the second).
    bool leaveAndReturn = false;
    // The defence sphere is shown, as a fine see-through grid.
    bool showDefenceSphere = false;
    MissionRules rules;
};

struct Mission {
    std::string name;
    std::vector<MicroMission> microMissions;
};

// Runs a mission: which micro mission is under way, how far along it is,
// and when the next one starts.
class MissionDirector {
public:
    explicit MissionDirector(Mission mission);

    // Counts the indicators reached in this step (buoys found, rings flown
    // through), and lets `seconds` pass. Once the
    // micro mission's objective is reached, "Completato" shows for
    // mission::completedSeconds, then the next micro mission starts. Says
    // whether a new one started in this step, so the scene can stage it.
    // After the last one the mission is finished and stays on "Completato".
    bool update(float seconds, int indicatorsReached);

    const Mission& mission() const;
    const MicroMission& current() const;
    std::size_t currentIndex() const;
    // How many of the micro mission's indicators have been reached so far.
    int done() const;
    bool objectiveReached() const;
    // The last micro mission is reached and its "Completato" has shown.
    bool finished() const;
    // What the objectives' panel shows now.
    Objective objective() const;

private:
    int total() const;

    Mission mission_;
    std::size_t current_ = 0;
    int done_ = 0;
    float completedFor_ = 0.0f;
    bool finished_ = false;
};

namespace tutorial {
// How far from the ship the buoys of "Guardati intorno" wait.
constexpr float buoyDistance = 30.0f;
} // namespace tutorial

// The tutorial's three rings, for a ship starting at `start` and looking
// towards -Z: one ahead (W), one to the side (A/D), one higher up (E/Q),
// between 20 and 28 units away, inside the defence sphere.
std::vector<RingGate> tutorialRings(Vec3 start);

// The tutorial's three aliens, for a ship starting at `start` and looking
// towards -Z: to the left of the rings and well apart from each other (some
// 20 units or more), nearer to farther (about 23, 28 and 38 units away),
// inside the defence sphere.
std::vector<Vec3> tutorialAliens(Vec3 start);

namespace tutorial {
// How far ahead of the ship the meteoroid of "Il primo meteoroide" shows.
constexpr float firstMeteoroidAhead = 35.0f;
// In "Lo scudo": how far ahead of the ship the meteoroid is born that heads
// for it, and how far the shield recharge then shows, ahead and higher up,
// off the way the meteoroid turned away goes on.
constexpr float drillMeteoroidAhead = 40.0f;
constexpr float drillBonusAhead = 15.0f;
// The two steps of the drill.
constexpr int drillSteps = 2;
// In "Fuori dalla sfera di difesa": how far from the defence sphere's
// centre the ring stands to fly out through, and the two steps.
constexpr float exitRingDistance = 60.0f;
constexpr int leaveAndReturnSteps = 2;
// In "Difendi la sfera": how many meteoroids to hit, of any size.
constexpr int defendHits = 10;
} // namespace tutorial

// The tutorial, for a ship starting at `start` and looking towards -Z, at
// the campaign's `difficulty`:
// "Guardati intorno", four buoys to find by looking round (left, right,
// above, behind), without moving, firing or meteoroids; then "Muoviti", the
// three rings to fly through, moving but without firing or meteoroids;
// then "Spara", the three aliens to hit with the lasers, without meteoroids;
// then "Il primo meteoroide", a large slow one ahead to destroy with all
// its pieces, as many as `difficulty` makes; then "Lo scudo", a meteoroid
// to let the shield turn away and a shield recharge to take; then "Fuori
// dalla sfera di difesa", out through a ring and back inside; last, "Difendi
// la sfera", the true stream of meteoroids, ten of them to hit.
Mission tutorialMission(Vec3 start, Difficulty difficulty);
