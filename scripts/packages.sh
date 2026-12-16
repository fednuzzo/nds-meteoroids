#!/bin/bash
# Makes both packages of the game (NDS-METEOR-103), on the Mac:
#
#   scripts/packages.sh
#
# 1. builds the Mac in build/ and runs the tests;
# 2. makes the Mac's disk image, Meteoroids-<version>-macos-arm64.dmg;
# 3. builds for Windows in build-windows/ with MinGW-w64 (ADR-14), using the
#    Mac's icon tool from step 1, and makes Meteoroids-<version>-windows-x64.zip;
# 4. copies both into dist/, which never goes into the repository.
#
# Stops at the first step that fails. Needs CMake and the developer tools, and
# MinGW-w64 from Homebrew (brew install mingw-w64).

set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"

if ! command -v x86_64-w64-mingw32-g++ > /dev/null; then
    echo "MinGW-w64 is missing: brew install mingw-w64" >&2
    exit 1
fi

jobs="$(sysctl -n hw.ncpu)"

echo "== The Mac: build and tests"
cmake -S . -B build > /dev/null
cmake --build build -j "$jobs"
ctest --test-dir build --output-on-failure -j "$jobs"

echo "== The Mac: the disk image"
cmake --build build --target package

echo "== Windows: build and the zip"
cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake > /dev/null
cmake --build build-windows -j "$jobs"
cmake --build build-windows --target package

echo "== The packages"
mkdir -p dist
version="$(sed -n 's/^project(Meteoroids VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)"
dmg="build/Meteoroids-${version}-macos-arm64.dmg"
zip="build-windows/Meteoroids-${version}-windows-x64.zip"
cp "$dmg" "$zip" dist/
ls -l "dist/$(basename "$dmg")" "dist/$(basename "$zip")"
