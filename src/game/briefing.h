#pragma once

#include "menu.h"

#include <string>

// The briefing that opens every mission (Federico's decisions,
// NDS-METEOR-67): over the stars of the title, without its name, a title, a
// text, and under them the only entry "Inizia missione". There is no way
// back from a briefing: the title is reached from the mission's pause menu.
// The same screen closes a finished mission, the debriefing (NDS-METEOR-89),
// with the only entry "Torna al titolo".
// Plain C++: no raylib here, so it can be tested without a window.

namespace briefing_look {
// In pixels of a window 720 high (ADR-9).
constexpr int titleFontSize = 56;
constexpr int textFontSize = 24;
constexpr int textLineHeight = 32;
constexpr int gapBelowTitle = 28;
constexpr int gapAboveMenu = 36;
// How wide the text may run before it breaks onto the next line.
constexpr int textWidth = 720;
} // namespace briefing_look

struct Briefing {
    std::string title;
    std::string text;
};

// The tutorial's briefing, as Federico wrote it.
Briefing tutorialBriefing();
// The screen that closes the tutorial once its last micro mission is done.
Briefing tutorialDebriefing();

class BriefingScreen {
public:
    static constexpr const char* startEntry = "Inizia missione";
    static constexpr const char* backToTitleEntry = "Torna al titolo";

    // A screen with `briefing` and the only entry `entry`.
    explicit BriefingScreen(Briefing briefing, const char* entry = startEntry);

    // Passes this frame's keys to the menu: says whether its only entry was
    // chosen. Esc does nothing.
    bool update(const MenuInput& input);

    const Briefing& briefing() const;
    const Menu& menu() const;

private:
    Briefing briefing_;
    Menu menu_;
};
