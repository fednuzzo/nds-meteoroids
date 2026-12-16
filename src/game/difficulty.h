#pragma once

#include <optional>
#include <string_view>

// The level of difficulty, on which the game's campaign will rest. For now
// it says how many times a meteoroid that is hit breaks apart (Federico's
// decision): the last size of the level, hit, vanishes; how long the
// ship's shield takes to charge again after a knock; and how many
// meteoroids come.
// Plain C++: no raylib here, so it can be tested without a window.

enum class Difficulty {
    Easy,    // "Facile"
    Normal,  // "Normale"
    Hard,    // "Difficile"
    Extreme, // "Estrema"
};

// How many times a meteoroid breaks apart: 1, 2, 3, 4.
int splitsOf(Difficulty difficulty);

// How long the shield takes to charge again from spent to full, in seconds
// of the scene's time: 5, 10, 15, 30.
float shieldRechargeSecondsOf(Difficulty difficulty);

// How often a large meteoroid is born, in seconds of the scene's time (5,
// 4, 3, 2), and how many large ones may fly at once (10, 18, 24, 32): from
// Facile, where there are few, to Estrema, where there are many.
float meteoroidSpawnSecondsOf(Difficulty difficulty);
int mostLargeMeteoroidsOf(Difficulty difficulty);

// The name shown in the options: "Facile", "Normale", "Difficile", "Estrema".
const char* labelOf(Difficulty difficulty);

// The level after this one; after Estrema comes Facile again.
Difficulty next(Difficulty difficulty);

// The name in the settings file ("facile", "normale", "difficile",
// "estrema"), and back: an unknown name gives nothing.
const char* settingNameOf(Difficulty difficulty);
std::optional<Difficulty> difficultyFromSettingName(std::string_view name);
