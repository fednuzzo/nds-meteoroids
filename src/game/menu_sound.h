#pragma once

#include "menu.h"

// The sound of the menus (Federico's decision, NDS-METEOR-73, ADR-13): a
// short click each time a menu is used, moving from one entry to another,
// choosing or changing one, or going back.
// Plain C++: no raylib here, so it can be tested without a window or sound.

// A short sound effect: what it is, and where its file is, relative to the
// folder of the executable. Its credits are in CREDITS.md.
struct SoundEffect {
    const char* title;
    const char* author;
    const char* file;
    float volume; // from 0 (silent) to 1 (full)
};

// The click of the menus.
inline constexpr SoundEffect menuClickSound{
    "Click Button",
    "aceeldon",
    "assets/sounds/aceeldon-click-button.mp3",
    0.6f,
};

// Whether a menu clicks in this frame: an arrow up or down, Enter, or Esc
// where Esc does something (`escCounts`; on the title and in a briefing it
// does nothing, so it stays silent).
bool menuClicks(const MenuInput& input, bool escCounts = true);
