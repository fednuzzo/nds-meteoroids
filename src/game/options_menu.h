#pragma once

#include "debug_toggles.h"
#include "menu.h"

#include <string>

// What happened in the options menu in one frame.
enum class OptionsChoice {
    None,    // nothing chosen
    Changed, // Enter switched an option on or off
    Back,    // Esc: back to the first level of the options
};

// The interface options ("INTERFACCIA" in src/game/options_screen): one entry
// for each thing of the debug scene that can be shown or hidden, each saying
// whether it is ON or OFF.
// Plain C++: no raylib here, so it can be tested without a window.
class OptionsMenu {
public:
    static constexpr const char* boundsSphereLabel = "Sfera dei confini";
    static constexpr const char* centreMarkerLabel = "Riferimento al centro";
    static constexpr const char* infoPanelLabel = "Pannello informazioni";
    static constexpr const char* distantStarsLabel = "Stelle lontane";
    static constexpr const char* sunLabel = "Sole";
    static constexpr const char* planetsLabel = "Pianeti";
    static constexpr const char* shipLabel = "Navetta";
    static constexpr const char* aimLabel = "Mirino";
    static constexpr const char* buoysLabel = "Boe";
    static constexpr const char* objectivesLabel = "Obiettivi";
    static constexpr const char* windLabel = "Vento";

    // The entries show the options as they are in `toggles`.
    explicit OptionsMenu(const DebugToggles& toggles);

    // Opens the menu on its first entry, showing `toggles` as they are.
    void open(const DebugToggles& toggles);

    // Passes this frame's keys to the menu. Enter switches the chosen option
    // in `toggles`, and its entry changes with it.
    OptionsChoice update(const MenuInput& input, DebugToggles& toggles);

    const Menu& menu() const;

private:
    void showToggles(const DebugToggles& toggles);

    Menu menu_;
};

// An entry's text: the option's name and its state, "Nome: ON" or "Nome: OFF".
std::string optionEntryText(const char* label, bool on);
