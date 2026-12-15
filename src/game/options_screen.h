#pragma once

#include "debug_toggles.h"
#include "menu.h"
#include "options_menu.h"

// The options of the game, reached from the title and from the pause menu.
// Three levels, all made with the reusable menu (ADR-6):
//   "OPZIONI"      - "Grafica", "Interfaccia"
//   "GRAFICA"      - how the game is shown (its entries come later)
//   "INTERFACCIA"  - what the debug scene shows, each ON or OFF
// Esc goes back one level; from the first one it closes the options.
// Plain C++: no raylib here, so it can be tested without a window.

enum class OptionsLevel {
    Main,      // "OPZIONI"
    Graphics,  // "GRAFICA"
    Interface, // "INTERFACCIA"
};

// What happened in the options in one frame.
enum class OptionsScreenEvent {
    None,    // nothing the game needs to know
    Changed, // an option was switched: time to save
    Closed,  // Esc on the first level: the options are gone
};

class OptionsScreen {
public:
    static constexpr const char* mainHeading = "OPZIONI";
    static constexpr const char* graphicsHeading = "GRAFICA";
    static constexpr const char* interfaceHeading = "INTERFACCIA";

    static constexpr const char* graphicsEntry = "Grafica";
    static constexpr const char* interfaceEntry = "Interfaccia";
    static constexpr const char* comingSoonEntry = "In arrivo";

    // The interface entries show the options as they are in `toggles`.
    explicit OptionsScreen(const DebugToggles& toggles);

    // Opens the options on their first level and first entry.
    void open(const DebugToggles& toggles);
    bool isOpen() const;

    OptionsLevel level() const;
    // The heading and the menu of the level shown now.
    const char* heading() const;
    const Menu& menu() const;

    // Passes this frame's keys to the level shown now. Enter on an
    // interface entry switches that option in `toggles`.
    OptionsScreenEvent update(const MenuInput& input, DebugToggles& toggles);

private:
    bool open_ = false;
    OptionsLevel level_ = OptionsLevel::Main;
    Menu main_;
    Menu graphics_;
    OptionsMenu interface_;
};
