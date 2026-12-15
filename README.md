# Meteoroids

A first-person take on the classic asteroid shooter, written in C++ for macOS.
You sit in the cockpit, the rocks come from every direction, and the big ones
break into smaller ones when you hit them.

*Un classico sparatutto spaziale, visto dalla cabina di pilotaggio. Scritto in C++ per macOS.*

## A demo of how people and AI agents work together

This game is built as a public demonstration of working with an AI agent
(Claude) inside [Quasar](https://nuzzodevstudio.com/products/quasar), the
project management tool by Nuzzo Dev Studio.

Every feature starts as a short issue in plain language. The agent analyses it,
makes a plan, writes the code and the tests, and records what it did. A person
checks the result and decides. The commit history of this repository is the
trace of that work.

This is a demonstration project, built on purpose. It is not a customer case.

## Status

Early stage: the game opens on a title screen, with stars flying behind the
name. Enter opens the debug scene, the test bench where game elements are
tried one at a time; it is still empty. Backspace goes back to the title, Esc
closes the game.

## Building

Requirements (macOS on Apple Silicon): Xcode command line tools and CMake 3.25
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
./build/meteoroids
```

The first command prepares the build in the `build` folder, the second
compiles, the third starts the game.

## Running the tests

The tests check the game logic without opening a window. They use
[Catch2](https://github.com/catchorg/Catch2) 3.16.1, which the build downloads
like raylib. After building, one command runs them all:

```sh
ctest --test-dir build --output-on-failure
```

It prints how many tests passed, and the details of any that failed.

## Contributing

This repository is a showcase and is not open to outside contributions for now.
You are welcome to read the code and the history.
