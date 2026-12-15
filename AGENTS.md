# AGENTS.md

Guide for any coding agent working in this repository. One set of instructions,
whichever agent reads it. `CLAUDE.md` only imports this file: rules go here.

## What this is

Meteoroids is a small first-person asteroid shooter in C++ for macOS. It is a
public demonstration of an agent and a person working together, tracked in
Quasar as project `NDS-METEOR`. Keep it small and readable: someone who does
not program should be able to follow what each change does from its issue
title.

## Stack

- C++20, built with CMake.
- raylib for the window, 3D drawing and input.
- Target: macOS on Apple Silicon. Do not add other platforms unless an issue asks.
- Test framework and any other dependency: decided in an issue, never added silently.

## Shape of the code

- **Game logic and drawing are separate.** Movement, collisions, splitting of
  rocks and score live in plain C++ with no raylib calls, so they run in
  automated tests without opening a window. Drawing and input stay thin.
- Code, identifiers and comments are in English. Issue texts are in Italian.
- Prefer a few small files over one large one. No clever tricks: readable first.

## How work is done

- **One issue, one branch.** The branch name comes from Quasar's proposal for
  the issue. Never work directly on `main`.
- Name the issue key (for example `NDS-METEOR-3`) in every commit subject.
- Read the issue and its plan in Quasar before editing. Move the issue to
  `IN_PROGRESS` before the first edit, as Quasar's own instructions say.
- Run the tests before asking for review. Report what you ran and what it printed.
- Only a person can confirm a game feels right to play. Do not claim it does:
  say what you checked and what is left for a human to try.
- Never rewrite the history of `main`. Never push to `main` without a person's say.

## What never goes in this repository

No credentials, tokens or keys. No customer data. No internal notes of Nuzzo
Dev Studio beyond what a public demonstration needs.
