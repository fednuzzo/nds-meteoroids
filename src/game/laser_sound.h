#pragma once

#include "menu_sound.h"

// The sound of the lasers (Federico's decision, NDS-METEOR-77, ADR-13): it
// plays each time the ship fires a pair of lasers. The flight says when it
// fired (Flight::shotsFired); src/main.cpp plays the sound.
// Plain C++: no raylib here, so it can be tested without a window or sound.

// The shot.
inline constexpr SoundEffect laserShotSound{
    "Laser",
    "ahmed_abdulaal",
    "assets/sounds/ahmed-abdulaal-laser.mp3",
    0.5f,
};

namespace laser_sound {
// How long the sound lasts, in seconds, and so how many of it can be heard at
// once at three shots a second: each new shot gets a voice of its own, so it
// does not cut the one before short.
constexpr float seconds = 1.65f;
constexpr int voices = 5;
} // namespace laser_sound
