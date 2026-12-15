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

Early stage: the repository is being set up. Nothing runs yet.

## Building

Requirements (macOS): Xcode command line tools, CMake and raylib.

```sh
brew install cmake raylib
```

Build and test instructions will be added together with the first code.

## Contributing

This repository is a showcase and is not open to outside contributions for now.
You are welcome to read the code and the history.
