#pragma once

// How big the interface is drawn: every size of text, box and margin is
// written for a window 720 high, and multiplied by the window's height over
// 720 (ADR-9). At 1440 everything is twice as big, at 360 half as big. Only
// the height counts: a wider window shows more, it does not grow the text.
// Plain C++: no raylib here, so it can be tested without a window.
class UiScale {
public:
    // The window height every interface size is written for.
    static constexpr int referenceHeight = 720;

    // The smallest window the game allows, so the text stays readable.
    static constexpr int minWindowWidth = 640;
    static constexpr int minWindowHeight = 360;

    // The scale for a window `windowHeight` pixels high. A height that is not
    // a real one (zero or less, as for a minimised window) gives scale 1.
    explicit UiScale(int windowHeight);

    // How much bigger than at 720 the interface is drawn.
    float factor() const;

    // A size written for a 720-high window, in pixels for this window:
    // rounded to the nearest pixel, and never less than one.
    int px(int sizeAt720) const;

private:
    float factor_ = 1.0f;
};
