#include <catch2/catch_test_macros.hpp>

#include "game/mission.h"

namespace {

// A mission of two micro missions, of two buoys and one buoy.
Mission twoSteps()
{
    MicroMission first;
    first.name = "Primo";
    first.buoyPositions = {{1.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}};
    MicroMission second;
    second.name = "Secondo";
    second.buoyPositions = {{3.0f, 0.0f, 0.0f}};
    second.rules.canFire = false;

    Mission mission;
    mission.name = "Prova";
    mission.microMissions = {first, second};
    return mission;
}

} // namespace

TEST_CASE("the tutorial starts with Guardati intorno: four buoys, only looking")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 1);
    const MicroMission& look = mission.microMissions[0];
    REQUIRE(look.name == "Guardati intorno");
    REQUIRE(look.description == "Individua i 4 indicatori muovendo il mouse");
    REQUIRE(look.counterLabel == "Indicatori individuati");

    const float d = tutorial::buoyDistance;
    REQUIRE(look.buoyPositions == std::vector<Vec3>{
        {-d, 0.0f, 0.0f}, {d, 0.0f, 0.0f}, {0.0f, d, 0.0f}, {0.0f, 0.0f, d}});
    REQUIRE_FALSE(look.rules.canMove);
    REQUIRE_FALSE(look.rules.canFire);
    REQUIRE_FALSE(look.rules.meteoroids);
}

TEST_CASE("the tutorial's buoys wait round wherever the ship starts")
{
    const Mission mission = tutorialMission({10.0f, 0.0f, 0.0f}, Difficulty::Normal);
    REQUIRE(mission.microMissions[0].buoyPositions[0]
        == Vec3{10.0f - tutorial::buoyDistance, 0.0f, 0.0f});
}

TEST_CASE("the director counts the buoys found, up to the objective")
{
    MissionDirector director(twoSteps());
    REQUIRE(director.currentIndex() == 0);
    REQUIRE(director.objective().name == "Primo");
    REQUIRE(director.objective().total == 2);

    director.update(0.1f, 1);
    REQUIRE(director.done() == 1);
    REQUIRE_FALSE(director.objectiveReached());
    REQUIRE_FALSE(director.objective().completed);

    director.update(0.1f, 1);
    REQUIRE(director.objectiveReached());
    REQUIRE(director.objective().completed);
}

TEST_CASE("a reached micro mission says Completato for two seconds, then the next starts")
{
    MissionDirector director(twoSteps());
    director.update(0.0f, 2);

    REQUIRE_FALSE(director.update(1.0f, 0));
    REQUIRE(director.currentIndex() == 0);
    REQUIRE(director.objective().completed);

    REQUIRE(director.update(1.0f, 0)); // two seconds: the next one starts
    REQUIRE(director.currentIndex() == 1);
    REQUIRE(director.objective().name == "Secondo");
    REQUIRE(director.done() == 0);
    REQUIRE_FALSE(director.objective().completed);
    REQUIRE_FALSE(director.current().rules.canFire);
}

TEST_CASE("after the last micro mission the mission is finished, still on Completato")
{
    MissionDirector director(twoSteps());
    director.update(0.0f, 2);
    director.update(2.0f, 0);
    director.update(0.0f, 1);
    REQUIRE_FALSE(director.finished());

    REQUIRE_FALSE(director.update(2.0f, 0));
    REQUIRE(director.finished());
    REQUIRE(director.currentIndex() == 1);
    REQUIRE(director.objective().completed);

    // Nothing more happens.
    REQUIRE_FALSE(director.update(5.0f, 3));
    REQUIRE(director.currentIndex() == 1);
}

TEST_CASE("more buoys found than there are count only up to the objective")
{
    MissionDirector director(twoSteps());
    director.update(0.0f, 5);
    REQUIRE(director.done() == 2);
}

TEST_CASE("after Guardati intorno the tutorial goes on with Muoviti: three rings, moving but not firing")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 2);
    REQUIRE(mission.microMissions[0].rings.empty());

    const MicroMission& move = mission.microMissions[1];
    REQUIRE(move.name == "Muoviti");
    REQUIRE(move.description == "Raggiungi gli indicatori: W/S avanti e indietro, A/D di lato, E/Q su e giù");
    REQUIRE(move.counterLabel == "Indicatori raggiunti");
    REQUIRE(move.buoyPositions.empty());
    REQUIRE(move.rings.size() == 3);
    REQUIRE(move.rules.canMove);
    REQUIRE_FALSE(move.rules.canFire);
    REQUIRE_FALSE(move.rules.meteoroids);
}

TEST_CASE("the tutorial's rings wait ahead, to the side and higher up, inside the defence sphere")
{
    const std::vector<RingGate> rings = tutorialRings({});
    REQUIRE(rings.size() == 3);
    // Ahead of a ship looking towards -Z, then to its right, then above.
    REQUIRE(rings[0].centre.z < 0.0f);
    REQUIRE(rings[1].centre.x > rings[0].centre.x);
    REQUIRE(rings[2].centre.y > rings[1].centre.y);
    for (const RingGate& ring : rings) {
        REQUIRE(length(ring.centre) >= 20.0f);
        REQUIRE(length(ring.centre) <= 35.0f);
        REQUIRE_FALSE(ring.passed);
    }
    // Wherever the ship starts.
    REQUIRE(tutorialRings({5.0f, 0.0f, 0.0f})[0].centre == rings[0].centre + Vec3{5.0f, 0.0f, 0.0f});
}

TEST_CASE("the director counts buoys and rings together towards the objective")
{
    MicroMission mixed;
    mixed.buoyPositions = {{1.0f, 0.0f, 0.0f}};
    mixed.rings = tutorialRings({});
    MissionDirector director(Mission{"Prova", {mixed}});
    REQUIRE(director.objective().total == 4);
    director.update(0.1f, 3);
    REQUIRE_FALSE(director.objectiveReached());
    director.update(0.1f, 1);
    REQUIRE(director.objectiveReached());
}

TEST_CASE("after Muoviti the tutorial goes on with Spara: three aliens to hit, without meteoroids")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 3);
    REQUIRE(mission.microMissions[0].aliens.empty());
    REQUIRE(mission.microMissions[1].aliens.empty());

    const MicroMission& shoot = mission.microMissions[2];
    REQUIRE(shoot.name == "Spara");
    REQUIRE(shoot.description == "Colpisci i bersagli con i laser: clic sinistro");
    REQUIRE(shoot.counterLabel == "Bersagli colpiti");
    REQUIRE(shoot.buoyPositions.empty());
    REQUIRE(shoot.rings.empty());
    REQUIRE(shoot.aliens == tutorialAliens({}));
    REQUIRE(shoot.rules.canMove);
    REQUIRE(shoot.rules.canFire);
    REQUIRE_FALSE(shoot.rules.meteoroids);
}

TEST_CASE("the tutorial's aliens wait to the left, well apart, nearer to farther, inside the defence sphere")
{
    const std::vector<Vec3> aliens = tutorialAliens({});
    REQUIRE(aliens.size() == 3);
    float last = 0.0f;
    for (const Vec3& alien : aliens) {
        REQUIRE(alien.x < 0.0f);
        REQUIRE(alien.z < 0.0f);
        REQUIRE(length(alien) > last);
        REQUIRE(length(alien) >= 20.0f);
        REQUIRE(length(alien) <= 40.0f);
        last = length(alien);
    }
    // Well apart from each other.
    for (std::size_t a = 0; a < aliens.size(); ++a) {
        for (std::size_t b = a + 1; b < aliens.size(); ++b) {
            REQUIRE(length(aliens[a] - aliens[b]) >= 20.0f);
        }
    }
    REQUIRE(tutorialAliens({5.0f, 0.0f, 0.0f})[0] == aliens[0] + Vec3{5.0f, 0.0f, 0.0f});
}

TEST_CASE("the director counts the aliens too towards the objective")
{
    MicroMission mixed;
    mixed.rings = tutorialRings({});
    mixed.aliens = tutorialAliens({});
    MissionDirector director(Mission{"Prova", {mixed}});
    REQUIRE(director.objective().total == 6);
}

TEST_CASE("after Spara comes Il primo meteoroide: one large slow one, as many hits as the level makes")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 4);
    for (std::size_t i = 0; i < 3; ++i) {
        REQUIRE_FALSE(mission.microMissions[i].slowMeteoroidAhead);
        REQUIRE(mission.microMissions[i].meteoroidHits == 0);
    }
    const MicroMission& first = mission.microMissions[3];
    REQUIRE(first.name == "Il primo meteoroide");
    REQUIRE(first.description == "Distruggi il meteoroide e tutti i suoi frammenti");
    REQUIRE(first.counterLabel == "Frammenti distrutti");
    REQUIRE(first.slowMeteoroidAhead == tutorial::firstMeteoroidAhead);
    REQUIRE(first.meteoroidHits == 7);
    REQUIRE(first.rules.canMove);
    REQUIRE(first.rules.canFire);
    REQUIRE_FALSE(first.rules.meteoroids);

    REQUIRE(tutorialMission({}, Difficulty::Easy).microMissions[3].meteoroidHits == 3);
    REQUIRE(tutorialMission({}, Difficulty::Extreme).microMissions[3].meteoroidHits == 31);
    MissionDirector director(Mission{"Prova", {first}});
    REQUIRE(director.objective().total == 7);
}

TEST_CASE("after Il primo meteoroide comes Lo scudo: two steps, no firing, moving allowed")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 5);
    for (std::size_t i = 0; i < 4; ++i) {
        REQUIRE_FALSE(mission.microMissions[i].shieldDrill);
    }
    const MicroMission& shield = mission.microMissions[4];
    REQUIRE(shield.name == "Lo scudo");
    REQUIRE(shield.description
        == "Resta fermo: lascia che lo scudo respinga il meteoroide, poi raccogli il bonus per ricaricarlo");
    REQUIRE(shield.counterLabel == "Passi completati");
    REQUIRE(shield.shieldDrill);
    REQUIRE(shield.rules.canMove);
    REQUIRE_FALSE(shield.rules.canFire);
    REQUIRE_FALSE(shield.rules.meteoroids);
    MissionDirector director(Mission{"Prova", {shield}});
    REQUIRE(director.objective().total == 2);
}

TEST_CASE("after Lo scudo comes Fuori dalla sfera di difesa: out through a ring and back, two steps")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() >= 6);
    for (std::size_t i = 0; i < 5; ++i) {
        REQUIRE_FALSE(mission.microMissions[i].leaveAndReturn);
    }
    const MicroMission& outside = mission.microMissions[5];
    REQUIRE(outside.name == "Fuori dalla sfera di difesa");
    REQUIRE(outside.description == "Esci dalla sfera di difesa attraverso l'anello: fuori lo scudo non si "
                                   "ricarica. Poi rientra seguendo il segnalino azzurro");
    REQUIRE(outside.counterLabel == "Passi completati");
    REQUIRE(outside.leaveAndReturn);
    REQUIRE(outside.rules.canMove);
    REQUIRE(outside.rules.canFire);
    REQUIRE_FALSE(outside.rules.meteoroids);
    MissionDirector director(Mission{"Prova", {outside}});
    REQUIRE(director.objective().total == 2);
}

TEST_CASE("last comes Difendi la sfera: the true stream, ten meteoroids to hit")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    REQUIRE(mission.microMissions.size() == 7);
    const MicroMission& defend = mission.microMissions[6];
    REQUIRE(defend.name == "Difendi la sfera");
    REQUIRE(defend.description == "Distruggi i meteoroidi che attraversano la sfera di difesa");
    REQUIRE(defend.counterLabel == "Meteoroidi colpiti");
    REQUIRE(defend.meteoroidHits == tutorial::defendHits);
    REQUIRE_FALSE(defend.slowMeteoroidAhead);
    REQUIRE(defend.rules.canMove);
    REQUIRE(defend.rules.canFire);
    REQUIRE(defend.rules.meteoroids);
    // The same at every level.
    REQUIRE(tutorialMission({}, Difficulty::Extreme).microMissions[6].meteoroidHits == 10);
    MissionDirector director(Mission{"Prova", {defend}});
    REQUIRE(director.objective().total == 10);
}

TEST_CASE("only Difendi la sfera shows the defence sphere")
{
    const Mission mission = tutorialMission({}, Difficulty::Normal);
    for (std::size_t i = 0; i + 1 < mission.microMissions.size(); ++i) {
        REQUIRE_FALSE(mission.microMissions[i].showDefenceSphere);
    }
    REQUIRE(mission.microMissions.back().name == "Difendi la sfera");
    REQUIRE(mission.microMissions.back().showDefenceSphere);
}
