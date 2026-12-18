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
// A hit that does not break a hard meteoroid (NDS-METEOR-115): the same
// sound, quieter.
constexpr float dentVolume = 0.25f;
} // namespace explosion_sound

// The same sound, far away (Federico's decision, NDS-METEOR-110): a
// meteoroid that hits the ground of the world below. Deeper, as a blast
// that large would be, and never as loud as one nearby; the larger the
// meteoroid, the louder. So the player knows that one fell even when
// looking elsewhere.
namespace impact_sound {
constexpr float pitch = 0.5f;  // half as high, and so twice as long
constexpr int voices = 7;      // one every second or so can fall at once
constexpr float quietest = 0.08f;
constexpr float perRadius = 0.06f;
constexpr float loudest = 0.55f;
} // namespace impact_sound

// How loud, from 0 to 1, the impact of a meteoroid of that `radius` is.
constexpr float impactVolume(float radius)
{
    const float volume = impact_sound::quietest + impact_sound::perRadius * radius;
    return volume < impact_sound::loudest ? volume : impact_sound::loudest;
}
