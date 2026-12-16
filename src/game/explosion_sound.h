#pragma once

#include "menu_sound.h"

// The sound of the explosions (Federico's decision, NDS-METEOR-78, ADR-13):
// it plays when a laser hits a meteoroid and when the ship is destroyed. The
// flight says when (Flight::explosions); src/main.cpp plays the sound.
// Plain C++: no raylib here, so it can be tested without a window or sound.

// The explosion.
inline constexpr SoundEffect explosionSound{
    "Medium Explosion",
    "freesound_community",
    "assets/sounds/freesound-community-medium-explosion.mp3",
    0.6f,
};

namespace explosion_sound {
// How long the sound lasts, in seconds, and so how many of it can be heard
// at once at three shots a second, each of them a hit: a new explosion gets
// a voice of its own, so it does not cut the one before short.
constexpr float seconds = 2.2f;
constexpr int voices = 7;
} // namespace explosion_sound
