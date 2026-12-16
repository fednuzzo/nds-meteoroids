#include "mission.h"

#include "meteoroid_hits.h"

#include <algorithm>
#include <utility>

MissionDirector::MissionDirector(Mission mission)
    : mission_(std::move(mission))
{
}

bool MissionDirector::update(float seconds, int indicatorsReached)
{
    if (finished_ || mission_.microMissions.empty()) {
        return false;
    }
    done_ = std::min(done_ + indicatorsReached, total());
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
    const MicroMission& micro = current();
    return static_cast<int>(micro.buoyPositions.size() + micro.rings.size() + micro.aliens.size())
        + micro.meteoroidHits + (micro.shieldDrill ? tutorial::drillSteps : 0)
        + (micro.leaveAndReturn ? tutorial::leaveAndReturnSteps : 0);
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

std::vector<RingGate> tutorialRings(Vec3 start)
{
    RingGate ahead{start + Vec3{0.0f, 0.0f, -20.0f}, {0.0f, 0.0f, -1.0f}};
    RingGate side{start + Vec3{15.0f, 0.0f, -20.0f}, {1.0f, 0.0f, 0.0f}};
    RingGate up{start + Vec3{15.0f, 12.0f, -20.0f}, {0.0f, 1.0f, 0.0f}};
    return {ahead, side, up};
}

std::vector<Vec3> tutorialAliens(Vec3 start)
{
    return {
        // Ahead and a little to the left...
        start + Vec3{-12.0f, 0.0f, -20.0f},
        // ...far out to the left and lower down...
        start + Vec3{-25.0f, -10.0f, -8.0f},
        // ...high up and farther ahead.
        start + Vec3{-4.0f, 16.0f, -34.0f},
    };
}

Mission tutorialMission(Vec3 start, Difficulty difficulty)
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

    MicroMission move;
    move.name = "Muoviti";
    move.description = "Raggiungi gli indicatori: W/S avanti e indietro, A/D di lato, E/Q su e giù";
    move.counterLabel = "Indicatori raggiunti";
    move.rings = tutorialRings(start);
    move.rules.canMove = true;
    move.rules.canFire = false;
    move.rules.meteoroids = false;

    MicroMission shoot;
    shoot.name = "Spara";
    shoot.description = "Colpisci i bersagli con i laser: clic sinistro";
    shoot.counterLabel = "Bersagli colpiti";
    shoot.aliens = tutorialAliens(start);
    shoot.rules.canMove = true;
    shoot.rules.canFire = true;
    shoot.rules.meteoroids = false;

    MicroMission firstMeteoroid;
    firstMeteoroid.name = "Il primo meteoroide";
    firstMeteoroid.description = "Distruggi il meteoroide e tutti i suoi frammenti";
    firstMeteoroid.counterLabel = "Frammenti distrutti";
    firstMeteoroid.slowMeteoroidAhead = tutorial::firstMeteoroidAhead;
    firstMeteoroid.meteoroidHits = hitsToClear(MeteoroidSize::Large, difficulty);
    firstMeteoroid.rules.canMove = true;
    firstMeteoroid.rules.canFire = true;
    firstMeteoroid.rules.meteoroids = false;

    MicroMission shield;
    shield.name = "Lo scudo";
    shield.description =
        "Resta fermo: lascia che lo scudo respinga il meteoroide, poi raccogli il bonus per ricaricarlo";
    shield.counterLabel = "Passi completati";
    shield.shieldDrill = true;
    shield.rules.canMove = true;
    shield.rules.canFire = false;
    shield.rules.meteoroids = false;

    MicroMission outside;
    outside.name = "Fuori dalla sfera di difesa";
    outside.description = "Esci dalla sfera di difesa attraverso l'anello: fuori lo scudo non si "
                          "ricarica. Poi rientra seguendo il segnalino azzurro";
    outside.counterLabel = "Passi completati";
    outside.leaveAndReturn = true;
    outside.rules.canMove = true;
    outside.rules.canFire = true;
    outside.rules.meteoroids = false;

    MicroMission defend;
    defend.name = "Difendi la sfera";
    defend.description = "Distruggi i meteoroidi che attraversano la sfera di difesa";
    defend.counterLabel = "Meteoroidi colpiti";
    defend.meteoroidHits = tutorial::defendHits;
    defend.showDefenceSphere = true;
    defend.rules.canMove = true;
    defend.rules.canFire = true;
    defend.rules.meteoroids = true;

    Mission mission;
    mission.name = "Addestramento";
    mission.microMissions.push_back(lookAround);
    mission.microMissions.push_back(move);
    mission.microMissions.push_back(shoot);
    mission.microMissions.push_back(firstMeteoroid);
    mission.microMissions.push_back(shield);
    mission.microMissions.push_back(outside);
    mission.microMissions.push_back(defend);
    return mission;
}
