#pragma once

#include "starfield.h"

// The state of the title screen: how long it has been shown, and the stars
// flying behind the title. Plain C++: no raylib here, so it can be tested
// without a window. How it looks is drawn in src/view/title_screen_view.

class TitleScreen {
public:
    static constexpr const char* titleText = "METEOROIDS";
    static constexpr const char* promptText = "Premi Invio per iniziare";

    // The prompt blinks slowly: shown, then hidden, then shown again.
    static constexpr float promptShownSeconds = 0.8f;
    static constexpr float promptHiddenSeconds = 0.4f;

    static constexpr int starCount = 300;

    explicit TitleScreen(unsigned int seed);

    // Advances the screen by `seconds`: the stars move, the prompt blinks.
    void update(float seconds);

    bool isPromptVisible() const;
    const Starfield& starfield() const;

private:
    float elapsedSeconds_ = 0.0f;
    Starfield starfield_;
};
