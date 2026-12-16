#pragma once

#include "menu_sound.h"
#include "screen_flow.h"

// The victory jingle (Federico's decision, NDS-METEOR-90, ADR-13): it plays
// once when a victory screen opens, for now the screen that closes the
// tutorial. While it plays the background music is silent; then the
// screen's track starts again from the beginning. src/main.cpp plays them.
// Plain C++: no raylib here, so it can be tested without a window or sound.

// The jingle.
inline constexpr SoundEffect victorySound{
    "Victory",
    "astralsynthesizer",
    "assets/sounds/astralsynthesizer-victory.mp3",
    0.7f,
};

namespace victory_sound {
// How long the jingle lasts, in seconds: the music waits as long.
constexpr float seconds = 3.1f;
} // namespace victory_sound

// Whether `screen` celebrates a victory with the jingle.
bool isVictoryScreen(Screen screen);

// When the jingle plays and how long the background music waits for it.
class VictoryJingle {
public:
    // Follows the screen shown in this frame and lets `seconds` pass. Says
    // whether the jingle starts now: when a victory screen opens.
    bool update(Screen screen, float seconds);
    // While the jingle plays on its victory screen, the music is silent.
    bool holdsMusic() const;
    // Ends the wait at once: when there is no jingle to hear.
    void finish();

private:
    Screen previous_ = firstScreen;
    float leftSeconds_ = 0.0f;
};
