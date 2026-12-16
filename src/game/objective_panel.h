#pragma once

#include <string>
#include <vector>

// The objectives' panel of a mission (Federico's decisions,
// NDS-METEOR-67): on the left of the screen, where the debug scene keeps
// its info panel, the name of the mission under way in yellow, under it what
// to do in white, and where it counts, how far along it is.
// Plain C++: no raylib here, so it can be tested without a window. The
// drawing in src/view/objective_panel_view only writes these lines.

namespace objective_panel {
// In pixels of a window 720 high (ADR-9).
constexpr int left = 10;
constexpr int top = 10;
constexpr int padding = 12;
constexpr int nameFontSize = 24;
constexpr int textFontSize = 18;
constexpr int nameLineHeight = 30;
constexpr int textLineHeight = 22;
// The gap between the panel and the info panel above it, when both show.
constexpr int gapBelowInfoPanel = 10;
// How wide the description may run before it breaks onto the next line.
constexpr int wrapWidth = 300;

constexpr const char* completedText = "Completato";
} // namespace objective_panel

// What the player has to do now.
struct Objective {
    std::string name;         // "Guardati intorno"
    std::string description;  // "Individua i 4 indicatori muovendo il mouse"
    std::string counterLabel; // "Indicatori individuati"
    int done = 0;
    int total = 0;            // 0: nothing to count
    bool completed = false;
};

// What kind of line it is, which says how it is drawn.
enum class ObjectiveLineKind {
    Name,        // big and yellow
    Description, // white
    Counter,     // white
    Completed,   // green
};

struct ObjectiveLine {
    ObjectiveLineKind kind;
    std::string text;
};

// The lines of the panel, top to bottom: the name, the description (still
// in one piece: the drawing breaks it to fit), the counter if there is
// something to count ("Indicatori individuati: 2/4"), and "Completato" once
// the objective is reached.
std::vector<ObjectiveLine> objectivePanelLines(const Objective& objective);

// The counter's line: "Indicatori individuati: 2/4", or "2/4" without a label.
std::string objectiveCounterText(const Objective& objective);
