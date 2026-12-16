#pragma once

#include "debug_toggles.h"
#include "difficulty.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// The user's settings, saved to a JSON file and read back the next time the
// game starts (ADR-8). Plain C++: no raylib here, so it can be tested
// without a window. The file lives in the user's data folder: on the Mac
// ~/Library/Application Support/Meteoroids (NDS-METEOR-96), since inside the
// app nothing may be written; on Windows %APPDATA%\Meteoroids
// (NDS-METEOR-101).
//
// The file looks like this:
//   { "sfera_dei_confini": true, "riferimento_al_centro": true,
//     "pannello_informazioni": false, "stelle_lontane": true,
//     "schermo_intero": true, "finestra_larghezza": 1280,
//     "finestra_altezza": 720, "difficolta": "normale" }
// Whatever is missing or of the wrong kind takes its default. A file that is
// not JSON at all gives the default settings: the game always starts. A file
// written before the graphics settings existed still counts, and starts the
// game in full screen.

inline constexpr const char* settingsFileName = "meteoroids-settings.json";

// How the game is shown: in full screen (the default) or in a window of the
// size given, in macOS's logical pixels.
struct GraphicsSettings {
    bool fullscreen = true;
    int windowWidth = 1280;
    int windowHeight = 720;

    bool operator==(const GraphicsSettings&) const = default;
};

// All the user's settings: what the debug scene shows ("Interfaccia"), how
// the game is shown ("Grafica") and how hard it is ("Gioco").
struct Settings {
    DebugToggles interfaceOptions;
    GraphicsSettings graphics;
    Difficulty difficulty = Difficulty::Normal;

    bool operator==(const Settings&) const = default;
};

// The settings as JSON text.
std::string settingsToJson(const Settings& settings);

// The settings read from JSON text. A window smaller than the smallest the
// game allows (or not a pair of whole numbers) goes back to 1280x720.
Settings settingsFromJson(std::string_view text);

// Reads the settings from the file at `path`: a missing or damaged file
// gives the default settings.
Settings loadSettings(const std::filesystem::path& path);

// Writes the settings to the file at `path`. Returns false if the file could
// not be written; the game goes on anyway.
bool saveSettings(const std::filesystem::path& path, const Settings& settings);

// Where the settings live (NDS-METEOR-96, NDS-METEOR-101, ADR-8).

// The name of the settings' folder, the same on every platform.
inline constexpr const char* settingsFolderName = "Meteoroids";

// On the Mac, the folder of the settings given the user's home folder:
// <home>/Library/Application Support/Meteoroids.
std::filesystem::path settingsDirectory(const std::filesystem::path& home);

// On Windows, the folder of the settings given the user's data folder
// (%APPDATA%, usually C:\Users\<name>\AppData\Roaming):
// <appData>\Meteoroids.
std::filesystem::path windowsSettingsDirectory(const std::filesystem::path& appData);

// Where an older game kept its settings, given the folder of the executable:
// next to it and, when it is inside an app (…/X.app/Contents/MacOS), next to
// the app too, where the build used to keep it.
std::vector<std::filesystem::path> olderSettingsFiles(
    const std::filesystem::path& executableDirectory);

// Gets `settingsFile` ready: creates its folder if missing and, if the file is
// not there yet, copies in the first of `olderFiles` that exists. Never
// overwrites a file already there. Says whether the folder is there to use.
bool prepareSettingsFile(const std::filesystem::path& settingsFile,
    const std::vector<std::filesystem::path>& olderFiles);
