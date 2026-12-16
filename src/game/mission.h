#pragma once

#include "objective_panel.h"
#include "vec3.h"

#include <cstddef>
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
    // The buoys it puts on the stage; for now its objective is to find
    // them all, so the counter goes up to their number.
    std::vector<Vec3> buoyPositions;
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

    // Counts the buoys found in this step, and lets `seconds` pass. Once the
    // micro mission's objective is reached, "Completato" shows for
    // mission::completedSeconds, then the next micro mission starts. Says
    // whether a new one started in this step, so the scene can stage it.
    // After the last one the mission is finished and stays on "Completato".
    bool update(float seconds, int buoysFound);

    const Mission& mission() const;
    const MicroMission& current() const;
    std::size_t currentIndex() const;
    // How many of the micro mission's buoys have been found so far.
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

// The tutorial, for a ship starting at `start` and looking towards -Z. For
// now one micro mission: "Guardati intorno", four buoys to find by looking
// round (left, right, above, behind), without moving, firing or meteoroids.
Mission tutorialMission(Vec3 start);
