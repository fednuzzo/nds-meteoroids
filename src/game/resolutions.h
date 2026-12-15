#pragma once

#include <array>
#include <string>
#include <vector>

// The window sizes offered in the "Grafica" options, and how to move through
// them. Sizes are in macOS's logical pixels (ADR-9).
// Plain C++: no raylib here, so it can be tested without a window.

struct Resolution {
    int width = 0;
    int height = 0;

    bool operator==(const Resolution&) const = default;
};

// The sizes on offer, smallest first.
inline constexpr std::array<Resolution, 4> presetResolutions{{
    {1280, 720},
    {1600, 900},
    {1920, 1080},
    {2560, 1440},
}};

// Whether a window of this size fits on a screen of the size given. It must
// be smaller than the screen both ways, as the window also has a title bar.
// A screen of unknown size (zero or less) takes any window.
bool fitsOnScreen(Resolution size, int screenWidth, int screenHeight);

// The sizes on offer that fit on a screen of the size given; at least the
// first one, even on a tiny screen.
std::vector<Resolution> resolutionsThatFit(int screenWidth, int screenHeight);

// The size after `current` among `choices`, going round to the first after
// the last. A size not among the choices (a window dragged by hand) moves to
// the first choice bigger than it, or to the first one.
Resolution nextResolution(const std::vector<Resolution>& choices, Resolution current);

// A size as text, "1600x900" (with an "x": raylib's font has no "×").
std::string resolutionText(Resolution size);
