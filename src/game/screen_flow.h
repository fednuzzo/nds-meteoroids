#pragma once

// Which screen the game is showing, and how it moves from one to the next.
// Plain C++: no raylib here, so it can be tested without a window.

enum class Screen {
    Title,   // the title screen, where the game starts
    Playing, // the match (empty for now)
};

// The screen shown when the game starts.
constexpr Screen firstScreen = Screen::Title;

// The screen to show next, given the current one and whether the player
// pressed the confirm key (Enter) in this frame.
Screen nextScreen(Screen current, bool confirmPressed);
