#include "mission.h"

#include <algorithm>
#include <utility>

MissionDirector::MissionDirector(Mission mission)
    : mission_(std::move(mission))
{
}

bool MissionDirector::update(float seconds, int buoysFound)
{
    if (finished_ || mission_.microMissions.empty()) {
        return false;
    }
    done_ = std::min(done_ + buoysFound, total());
    if (!objectiveReached()) {
        return false;
    }
    completedFor_ += seconds;
    if (completedFor_ < mission::completedSeconds) {
        return false;
    }
    if (current_ + 1 >= mission_.microMissions.size()) {
        finished_ = true;
        return false;
    }
    ++current_;
    done_ = 0;
    completedFor_ = 0.0f;
    return true;
}

const Mission& MissionDirector::mission() const
{
    return mission_;
}

const MicroMission& MissionDirector::current() const
{
    return mission_.microMissions[current_];
}

std::size_t MissionDirector::currentIndex() const
{
    return current_;
}

int MissionDirector::done() const
{
    return done_;
}

int MissionDirector::total() const
{
    return static_cast<int>(current().buoyPositions.size());
}

bool MissionDirector::objectiveReached() const
{
    return done_ >= total();
}

bool MissionDirector::finished() const
{
    return finished_;
}

Objective MissionDirector::objective() const
{
    const MicroMission& micro = current();
    Objective objective;
    objective.name = micro.name;
    objective.description = micro.description;
    objective.counterLabel = micro.counterLabel;
    objective.done = done_;
    objective.total = total();
    objective.completed = objectiveReached();
    return objective;
}

Mission tutorialMission(Vec3 start)
{
    const float d = tutorial::buoyDistance;
    MicroMission lookAround;
    lookAround.name = "Guardati intorno";
    lookAround.description = "Individua i 4 indicatori muovendo il mouse";
    lookAround.counterLabel = "Indicatori individuati";
    // The ship looks towards -Z: left is -X, right +X, up +Y, behind +Z.
    lookAround.buoyPositions = {
        start + Vec3{-d, 0.0f, 0.0f},
        start + Vec3{d, 0.0f, 0.0f},
        start + Vec3{0.0f, d, 0.0f},
        start + Vec3{0.0f, 0.0f, d},
    };
    lookAround.rules.canMove = false;
    lookAround.rules.canFire = false;
    lookAround.rules.meteoroids = false;

    Mission mission;
    mission.name = "Addestramento";
    mission.microMissions.push_back(lookAround);
    return mission;
}
