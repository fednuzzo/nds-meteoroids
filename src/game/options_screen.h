#pragma once

#include "menu.h"
#include "options_menu.h"
#include "resolutions.h"
#include "settings.h"

#include <string>
#include <vector>

// The options of the game, reached from the title and from the pause menu.
// Three levels, all made with the reusable menu (ADR-6):
//   "OPZIONI"      - "Grafica", "Interfaccia", "Gioco"
//   "GRAFICA"      - full screen ON or OFF, and the size of the window
//   "INTERFACCIA"  - what the debug scene shows, each ON or OFF
//   "GIOCO"        - the level of difficulty
// Esc goes back one level; from the first one it closes the options.
// Plain C++: no raylib here, so it can be tested without a window.

enum class OptionsLevel {
    Main,      // "OPZIONI"
    Graphics,  // "GRAFICA"
    Interface, // "INTERFACCIA"
    Game,      // "GIOCO"
};

// What happened in the options in one frame.
enum class OptionsScreenEvent {
    None,    // nothing the game needs to know
    Changed, // an option was changed: time to apply it and save
    Closed,  // Esc on the first level: the options are gone
};

class OptionsScreen {
public:
    static constexpr const char* mainHeading = "OPZIONI";
    static constexpr const char* graphicsHeading = "GRAFICA";
    static constexpr const char* interfaceHeading = "INTERFACCIA";
    static constexpr const char* gameHeading = "GIOCO";

    static constexpr const char* graphicsEntry = "Grafica";
    static constexpr const char* interfaceEntry = "Interfaccia";
    static constexpr const char* gameEntry = "Gioco";
    static constexpr const char* difficultyLabel = "Difficoltà";
    static constexpr const char* fullscreenLabel = "Schermo intero";
    static constexpr const char* resolutionLabel = "Risoluzione";

    // The entries show the settings as they are.
    explicit OptionsScreen(const Settings& settings);

    // Opens the options on their first level and first entry. `resolutions`
    // are the window sizes "Risoluzione" goes through, those that fit on the
    // screen.
    void open(const Settings& settings, std::vector<Resolution> resolutions);
    bool isOpen() const;

    // Shows the settings as they are now, as after the window was dragged to
    // another size while the options were open.
    void showSettings(const Settings& settings);

    OptionsLevel level() const;
    // The heading and the menu of the level shown now.
    const char* heading() const;
    const Menu& menu() const;

    // Passes this frame's keys to the level shown now. Enter on an entry
    // changes that setting in `settings`: an interface option or full screen
    // is switched, the resolution moves to the next size, the difficulty to
    // the next level.
    OptionsScreenEvent update(const MenuInput& input, Settings& settings);

private:
    bool open_ = false;
    OptionsLevel level_ = OptionsLevel::Main;
    Menu main_;
    Menu graphics_;
    Menu game_;
    OptionsMenu interface_;
    std::vector<Resolution> resolutions_;
};

// The entries of "GRAFICA": "Schermo intero: ON" and "Risoluzione: 1600x900".
std::string fullscreenEntryText(bool fullscreen);
std::string resolutionEntryText(int windowWidth, int windowHeight);
// The entry of "GIOCO": "Difficoltà: Normale".
std::string difficultyEntryText(Difficulty difficulty);
