#pragma once

// Which screen the game is showing, and how it moves from one to the next.
// Plain C++: no raylib here, so it can be tested without a window.

enum class Screen {
    Title, // the title screen, where the game starts
    Debug, // the debug scene, where game elements are tried one at a time
};

// The screen shown when the game starts.
constexpr Screen firstScreen = Screen::Title;

// The keys that move between screens, as pressed in this frame.
struct ScreenInput {
    bool confirmPressed = false; // Enter
    bool backPressed = false;    // Backspace
};

// The screen to show next, given the current one and this frame's input.
Screen nextScreen(Screen current, const ScreenInput& input);
