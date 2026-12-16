#pragma once

#include "menu_sound.h"

// The ding of an indicator reached (Federico's decision, NDS-METEOR-79,
// ADR-13): it plays when a buoy is found and when a ring is flown through.
// The flight says when (Flight::indicatorsReached); src/main.cpp plays it.
// Plain C++: no raylib here, so it can be tested without a window or sound.

// The ding.
inline constexpr SoundEffect objectiveSound{
    "Ding",
    "freesound_community",
    "assets/sounds/freesound-community-ding.mp3",
    0.6f,
};

namespace objective_sound {
// How long the sound lasts, in seconds. A buoy takes a second of aiming and
// the rings stand well apart, so at most two dings sound at once.
constexpr float seconds = 1.65f;
constexpr int voices = 2;
} // namespace objective_sound
