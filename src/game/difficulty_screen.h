#pragma once

#include "difficulty.h"
#include "menu.h"

// What happened on the choice of the level in one frame.
enum class DifficultyChoice {
    None,   // nothing chosen yet
    Chosen, // Enter: this level for the campaign
    Back,   // Esc: back to the title
};

// The choice of the level of difficulty that opens a new campaign
// (Federico's decision, NDS-METEOR-67): "DIFFICOLTÀ" and the four levels,
// over the stars of the title. It opens on the level saved in the options;
// the one chosen is the campaign's, and does not change the options.
// Plain C++: no raylib here, so it can be tested without a window.
class DifficultyScreen {
public:
    static constexpr const char* headingText = "DIFFICOLTÀ";

    DifficultyScreen();

    // Shows the levels with `saved` selected.
    void open(Difficulty saved);

    // Passes this frame's keys to the menu.
    DifficultyChoice update(const MenuInput& input);

    // The level selected now, the one chosen once Enter is pressed.
    Difficulty selected() const;
    const Menu& menu() const;

private:
    Menu menu_;
};
