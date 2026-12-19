# Building, testing, packaging

How to build Meteoroids from its source, as of version 0.10. The short
version is in the [README](../README.md).

## Building

Requirements (macOS 26.0 or later on Apple Silicon): Xcode command line tools and CMake 3.25
or newer.

```sh
brew install cmake
```

raylib does not need to be installed: the build downloads raylib 6.2 and
compiles it together with the game. The first build therefore needs an internet
connection and takes a minute longer.

From the repository folder:

```sh
cmake -S . -B build
cmake --build build
open build/Meteoroids.app
```

The first command prepares the build in the `build` folder, the second
compiles the game as a Mac app, `build/Meteoroids.app`, with its music,
sounds and logo inside, and the third starts it (or double-click it in the
Finder). It runs on macOS 26.0 or later, on Apple Silicon. The app's icon, a
glowing wireframe meteoroid, is drawn by code during the build
(`tools/make_icon.cpp`); no picture of it is kept in the repository.

The game is built with the compiler's optimizations. To look for a mistake
with a debugger, prepare the build with `-DCMAKE_BUILD_TYPE=Debug` in the
first command (better in a folder of its own, `-B build-debug`): the game is
several times slower that way.

## Building for Windows

The same Mac builds the game for Windows x64 too, with MinGW-w64. Build the
Mac first (see above): the Windows build draws the executable's icon with
the Mac's icon tool, `build/meteoroids_icon`.

```sh
brew install mingw-w64
cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
cmake --build build-windows
```

It writes `build-windows/Meteoroids.exe`, with the same meteoroid icon as
the Mac's app inside it, and the `assets` folder next to it: copy both to a
Windows PC (Windows 10 or later, 64-bit) and start `Meteoroids.exe`. The
tests are not built there; they run on the Mac.

## Building a package

To play on another computer, make the packages. One command builds the Mac
and Windows, runs the tests and makes both (it needs MinGW-w64, see
"Building for Windows"):

```sh
scripts/packages.sh
```

It writes them into `dist/` (the number is the game's version):

- `Meteoroids-0.10-macos-arm64.dmg`, for a Mac (macOS 26.0 or later, Apple
  Silicon): open it and drag Meteoroids onto Applications. The app is signed
  with a local signature, not by an Apple developer account, so the first
  time macOS refuses to open it: open System Settings → Privacy & Security,
  and under "Security" choose "Open Anyway" for Meteoroids (or, in a
  terminal, `xattr -dr com.apple.quarantine /Applications/Meteoroids.app`).
  From then on it opens with a double-click.
- `Meteoroids-0.10-windows-x64.zip`, for a Windows PC (Windows 10 or later,
  64-bit): unzip it anywhere and start `Meteoroids.exe` in the `Meteoroids`
  folder. The game is not signed, so the first time Windows SmartScreen
  says it protected the PC: choose "More info" ("Ulteriori informazioni"),
  then "Run anyway" ("Esegui comunque").

Either can also be made alone, in its build folder:
`cmake --build build --target package` for the Mac,
`cmake --build build-windows --target package` for Windows. The packages
never go into the repository.

## Running the tests

The tests check the game logic without opening a window. They use
[Catch2](https://github.com/catchorg/Catch2) 3.16.1, which the build downloads
like raylib. After building, one command runs them all:

```sh
ctest --test-dir build --output-on-failure
```

It prints how many tests passed, and the details of any that failed.

## Looking at a model while it is designed

The models are made by code, and this shows them on their own, before they go
into the game (on the Mac only; it never goes into the packages):

```
cmake --build build
cmake --build build --target models
open build/ModelViewer.app
```

The window has the ship in the middle of a grid in metres. Drag or use the
arrows to turn it, the wheel to zoom, L for its net of lines, Space to compare
with the version before, S to bring the sun behind you, G to see it
as in the game, R to start over. Leave
it open: each time the code of a model changes, run the second command again
and the window shows the new shape, from where you were looking. If the code
does not build, the last good shape stays.

The window saves where it looks from, so the same picture can be drawn with no
window at all:

```
build/ModelViewer.app/Contents/MacOS/ModelViewer --shot ship.png
```

The models are listed in `tools/viewer/export_models.cpp`. Their files stay in
`build/models`, out of the repository.

## Preflight before a release

Before a version is promoted to `main`, its commit goes through a preflight
reported to Quasar, the project's tracker: a script builds the commit from
scratch in a separate checkout, runs the tests and sends Quasar the commands,
their exit codes and durations, and the test totals. Quasar decides whether
it is green, and the promotion request shows it.

```sh
QUASAR_TEST_RUN_URL=<reportUrl> QUASAR_TEST_RUN_TOKEN=<token> scripts/preflight.sh <sha>
```

The address and the one-use token come from Quasar for that commit. The
script needs only `git`, `cmake`, `ctest`, `curl`, `jq` and `perl`.
