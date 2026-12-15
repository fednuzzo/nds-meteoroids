#pragma once

#include "menu.h"

// What the player chose in the pause menu in one frame.
enum class PauseChoice {
    None,        // nothing chosen, or the menu is closed
    Continue,    // "Continua", or Esc: the menu closes and the scene goes on
    OpenOptions, // "Opzioni": the options menu
    BackToTitle, // "Torna al titolo": the menu closes, back to the title
};

// The pause menu of the debug scene: open or closed, and what was chosen.
// Plain C++: no raylib here, so it can be tested without a window.
class PauseMenu {
public:
    static constexpr const char* headingText = "PAUSA";
    static constexpr const char* continueEntry = "Continua";
    static constexpr const char* optionsEntry = "Opzioni";
    static constexpr const char* backToTitleEntry = "Torna al titolo";

    PauseMenu();

    // Opens the menu on its first entry.
    void open();
    bool isOpen() const;

    // Passes this frame's keys to the open menu; a closed menu does nothing.
    // Esc and "Continua" close it, and so does "Torna al titolo".
    PauseChoice update(const MenuInput& input);

    const Menu& menu() const;

private:
    Menu menu_;
    bool open_ = false;
};
