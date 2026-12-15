#pragma once

// Which screen the game is showing, and how it moves from one to the next.
// Plain C++: no raylib here, so it can be tested without a window.

enum class Screen {
    Title, // the title screen, where the game starts
    Debug, // the debug scene, where game elements are tried one at a time
};

// The screen shown when the game starts.
constexpr Screen firstScreen = Screen::Title;

// What moves between screens, as it happened in this frame.
struct ScreenInput {
    bool debugChosen = false;       // "Debug" chosen in the title menu
    bool backToTitleChosen = false; // "Torna al titolo" chosen in the pause menu
};

// The screen to show next, given the current one and this frame's input.
Screen nextScreen(Screen current, const ScreenInput& input);
