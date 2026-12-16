#pragma once

#include "screen_flow.h"

// The background music and the "now playing" note shown at the bottom of the
// screen when a track starts or starts again (ADR-10): one track on the
// title's screens, another in the game's scenes (NDS-METEOR-74).
// Plain C++: no raylib here, so it can be tested without a window or sound.

// A piece of music: what is shown on screen, and where its file is, relative
// to the folder of the executable. Its credits are in CREDITS.md.
struct Track {
    const char* title;
    const char* author;
    const char* file;
};

// The track of the title's screens: the title, the choice of the level and
// the briefing.
inline constexpr Track titleTrack{
    "Future 8bit",
    "boons_freak",
    "assets/music/boons-freak-future-8bit.mp3",
};

// The track of the game's scenes: a mission and the debug scene.
inline constexpr Track inGameTrack{
    "Retro Music",
    "kulakovka",
    "assets/music/kulakovka-retro-music.mp3",
};

// Which track plays on `screen`, over and over. Moving to a screen with the
// other track stops the one playing and starts the other from the beginning.
const Track& trackFor(Screen screen);

// How the music sounds: half volume, under everything else.
inline constexpr float backgroundMusicVolume = 0.5f;

// The note that says which track is playing: fully shown for a few seconds,
// then fading away. It is hidden until the first `show`.
class NowPlayingBanner {
public:
    static constexpr float shownSeconds = 5.0f; // fully visible
    static constexpr float fadeSeconds = 1.0f;  // then fades out

    // Shows the note from the start, as when the track starts again.
    void show();

    // Moves the note's clock on by `seconds` of real time.
    void update(float seconds);

    // How visible the note is: 1 while fully shown, down to 0 as it fades.
    float alpha() const;
    bool isVisible() const;

private:
    float elapsedSeconds_ = shownSeconds + fadeSeconds; // hidden at first
};

// Whether the track has started again between two frames: its play time has
// gone back instead of forward, as it does when a looping track wraps round.
bool trackStartedAgain(float previousSeconds, float currentSeconds);
