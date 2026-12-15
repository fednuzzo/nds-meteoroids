#pragma once

#include "debug_toggles.h"

#include <filesystem>
#include <string>
#include <string_view>

// The user's settings, saved to a JSON file and read back the next time the
// game starts. Plain C++: no raylib here, so it can be tested without a
// window. Where the file lives (next to the executable) is decided in
// src/main.cpp.
//
// The file looks like this:
//   { "sfera_dei_confini": true, "riferimento_al_centro": true,
//     "pannello_informazioni": false, "stelle_lontane": true }
// Whatever is missing or not true/false takes its default (ON). A file that
// is not JSON at all gives the default settings: the game always starts.

inline constexpr const char* settingsFileName = "meteoroids-settings.json";

// The settings as JSON text.
std::string settingsToJson(const DebugToggles& settings);

// The settings read from JSON text.
DebugToggles settingsFromJson(std::string_view text);

// Reads the settings from the file at `path`: a missing or damaged file
// gives the default settings.
DebugToggles loadSettings(const std::filesystem::path& path);

// Writes the settings to the file at `path`. Returns false if the file could
// not be written; the game goes on anyway.
bool saveSettings(const std::filesystem::path& path, const DebugToggles& settings);
