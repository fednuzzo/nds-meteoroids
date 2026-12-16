#pragma once

#include "difficulty.h"
#include "menu.h"

namespace difficulty_screen {
// The level the choice opens on, as a suggestion (Federico's decision,
// NDS-METEOR-83), whatever the options say.
constexpr Difficulty suggested = Difficulty::Normal;
} // namespace difficulty_screen

// What happened on the choice of the level in one frame.
enum class DifficultyChoice {
    None,   // nothing chosen yet
    Chosen, // Enter: this level for the campaign
    Back,   // Esc: back to the title
};

// The choice of the level of difficulty that opens a new campaign
// (Federico's decision, NDS-METEOR-67): "DIFFICOLTÀ" and the four levels,
// over the stars of the title. It always opens on "Normale", as a
// suggestion; the one chosen is the campaign's, and does not change the
// options, whose level stays the debug scene's.
// Plain C++: no raylib here, so it can be tested without a window.
class DifficultyScreen {
public:
    static constexpr const char* headingText = "DIFFICOLTÀ";

    DifficultyScreen();

    // Shows the levels with the suggested one, "Normale", selected.
    void open();

    // Passes this frame's keys to the menu.
    DifficultyChoice update(const MenuInput& input);

    // The level selected now, the one chosen once Enter is pressed.
    Difficulty selected() const;
    const Menu& menu() const;

private:
    Menu menu_;
};
