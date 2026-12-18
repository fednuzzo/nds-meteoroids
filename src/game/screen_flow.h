#pragma once

// Which screen the game is showing, and how it moves from one to the next.
// Plain C++: no raylib here, so it can be tested without a window.

enum class Screen {
    Title,            // the title screen, where the game starts
    Debug,            // the debug scene, where game elements are tried one at a time
    ChooseMap,        // "Debug": the map to open the debug scene in
    ChooseDifficulty, // "Nuova campagna": the level of difficulty of the campaign
    Briefing,         // the briefing that opens a mission
    Mission,          // a mission of the campaign, out of the debug scene
    Debriefing,       // the screen that closes a finished mission
};

// The screen shown when the game starts.
constexpr Screen firstScreen = Screen::Title;

// What moves between screens, as it happened in this frame.
struct ScreenInput {
    bool debugChosen = false;       // "Debug" chosen in the title menu
    bool mapChosen = false;         // a map chosen for the debug scene
    bool mapBack = false;           // Esc on the choice of the map
    bool backToTitleChosen = false; // "Torna al titolo" chosen in a pause menu
    bool newCampaignChosen = false; // "Nuova campagna" chosen in the title menu
    bool difficultyChosen = false;  // a level chosen for the campaign
    bool difficultyBack = false;    // Esc on the choice of the level
    bool missionStarted = false;    // "Inizia missione" chosen in the briefing
    bool missionCompleted = false;  // the mission's last micro mission is done
};

// The screen to show next, given the current one and this frame's input.
Screen nextScreen(Screen current, const ScreenInput& input);
