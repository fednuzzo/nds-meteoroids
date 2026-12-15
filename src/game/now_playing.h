#pragma once

// The background music and the "now playing" note shown at the bottom of the
// screen when the track starts or starts again (ADR-10).
// Plain C++: no raylib here, so it can be tested without a window or sound.

// A piece of music: what is shown on screen, and where its file is, relative
// to the folder of the executable. Its credits are in CREDITS.md.
struct Track {
    const char* title;
    const char* author;
    const char* file;
};

// The one track the game plays, over and over.
inline constexpr Track backgroundTrack{
    "Retro Music",
    "kulakovka",
    "assets/music/kulakovka-retro-music.mp3",
};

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
