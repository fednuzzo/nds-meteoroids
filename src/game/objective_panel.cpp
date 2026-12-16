#include "objective_panel.h"

#include <format>

std::string objectiveCounterText(const Objective& objective)
{
    const std::string count = std::format("{}/{}", objective.done, objective.total);
    if (objective.counterLabel.empty()) {
        return count;
    }
    return objective.counterLabel + ": " + count;
}

std::vector<ObjectiveLine> objectivePanelLines(const Objective& objective)
{
    std::vector<ObjectiveLine> lines;
    lines.push_back({ObjectiveLineKind::Name, objective.name});
    if (!objective.description.empty()) {
        lines.push_back({ObjectiveLineKind::Description, objective.description});
    }
    if (objective.total > 0) {
        lines.push_back({ObjectiveLineKind::Counter, objectiveCounterText(objective)});
    }
    if (objective.completed) {
        lines.push_back({ObjectiveLineKind::Completed, objective_panel::completedText});
    }
    return lines;
}
