#pragma once

#include <filesystem>

// Where the game finds its files that are not made by code (the music, the
// sounds and the logo, ADR-10, ADR-11, ADR-13) (NDS-METEOR-95). In the app,
// Meteoroids.app, the executable sits in Contents/MacOS and the files in
// Contents/Resources; run from the build folder without an app, they sit
// next to the executable. Plain C++: no raylib here, so it can be tested
// without a window.

// The folder that holds the `assets` folder, given the folder of the
// executable.
std::filesystem::path resourceDirectory(const std::filesystem::path& executableDirectory);
