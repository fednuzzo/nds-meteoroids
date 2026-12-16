#include <catch2/catch_test_macros.hpp>

#include "game/objective_panel.h"

#include <string>

namespace {

Objective lookAround(int done)
{
    Objective objective;
    objective.name = "Guardati intorno";
    objective.description = "Individua i 4 indicatori muovendo il mouse";
    objective.counterLabel = "Indicatori individuati";
    objective.done = done;
    objective.total = 4;
    return objective;
}

} // namespace

TEST_CASE("the panel shows the name, then what to do, then how far along it is")
{
    const std::vector<ObjectiveLine> lines = objectivePanelLines(lookAround(2));
    REQUIRE(lines.size() == 3);
    REQUIRE(lines[0].kind == ObjectiveLineKind::Name);
    REQUIRE(lines[0].text == "Guardati intorno");
    REQUIRE(lines[1].kind == ObjectiveLineKind::Description);
    REQUIRE(lines[1].text == "Individua i 4 indicatori muovendo il mouse");
    REQUIRE(lines[2].kind == ObjectiveLineKind::Counter);
    REQUIRE(lines[2].text == "Indicatori individuati: 2/4");
}

TEST_CASE("a reached objective says Completato at the bottom")
{
    Objective objective = lookAround(4);
    objective.completed = true;
    const std::vector<ObjectiveLine> lines = objectivePanelLines(objective);
    REQUIRE(lines.size() == 4);
    REQUIRE(lines.back().kind == ObjectiveLineKind::Completed);
    REQUIRE(lines.back().text == "Completato");
}

TEST_CASE("with nothing to count there is no counter")
{
    Objective objective;
    objective.name = "Torna al centro";
    objective.description = "Segui il segnalino";
    const std::vector<ObjectiveLine> lines = objectivePanelLines(objective);
    REQUIRE(lines.size() == 2);
    REQUIRE(lines[1].kind == ObjectiveLineKind::Description);
}

TEST_CASE("a counter without a label is just the numbers")
{
    Objective objective = lookAround(1);
    objective.counterLabel.clear();
    REQUIRE(objectiveCounterText(objective) == "1/4");
}
