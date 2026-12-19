# Meteoroids

![The NDS88 over the Moon, with the Earth over its horizon](docs/images/moon.jpg)

A space shooter in three dimensions, in the spirit of the classic asteroid
games: fly the NDS88, break the rocks, keep them off the Moon. Written from
scratch in C++ for macOS and Windows.

*Uno sparatutto spaziale in tre dimensioni, nello spirito dei classici con gli
asteroidi: pilota la NDS88, spacca le rocce, difendi la Luna. Scritto da zero
in C++ per macOS e Windows.*

**[Download the game for Mac or Windows](https://github.com/fednuzzo/nds-meteoroids/releases/tag/release-0.10)**
*Scarica il gioco per Mac o Windows*

> **This showcase ends here, at version 0.10.** It did what it was made for.
> The game goes on in private; this repository stays as it is, to be read.

## A person and an AI agent, working together

Meteoroids began on 15 December 2026 as a black window that opened and closed.
By 19 December it was what you see on this page. It was made by two:

- **A person**, Federico Nuzzo, with the ideas, the taste and the last word:
  what the game is, how it should feel, what was not good enough yet.
- **An AI agent**, Claude, which analysed each request, wrote the code and the
  tests, and looked at its own pictures of the game to judge the result.

They worked inside [Quasar](https://nuzzodevstudio.com/products/quasar), the
project management tool by Nuzzo Dev Studio. Every feature started as a short
issue in plain language, had its own branch, and went in only after a person
had tried it and said yes. Some 120 issues and 650 automated tests later, the
history of this repository is the trace of that work: each commit names its
issue.

This is a demonstration, built on purpose. It is not a customer case.

## What is in it

| | |
| --- | --- |
| ![A colossal meteoroid covered in red-hot cracks](docs/images/colossal.jpg) | ![Meteoroids falling on the Moon among fresh craters](docs/images/craters.jpg) |
| **Rocks that take a beating.** The colossal ones are 400 metres across: hit after hit, red-hot cracks open until they burst. | **A Moon that remembers.** What gets past you falls, burns, blows up and leaves a crater that stays. |
| ![The sun, and the night side of the Earth](docs/images/sun.jpg) | ![The NDS88, the player's ship](docs/images/nds88.jpg) |
| **A sky made of maths.** A sun that burns and dazzles, an Earth with its climates and the lights of its cities. | **The NDS88.** An explorer's ship, drawn by code too: 7740 triangles. |

- **Everything you see in the game is made by code**: no 3D models or pictures
  from files, and no shaders of its own. The studio's logo on the title screen
  is the one exception.
- A tutorial in seven small missions, four levels of difficulty, a shield to
  look after, and the first map where a world has to be defended.
- The music and the sounds come from Pixabay: see [CREDITS.md](CREDITS.md).

The pictures on this page were drawn by the game itself and are not retouched;
the scenes were set up for the occasion.

## Trying it

The quickest way is to [download it](https://github.com/fednuzzo/nds-meteoroids/releases/tag/release-0.10).
To build it yourself you need a Mac with Apple Silicon and macOS 26.0 or later, Xcode's command line tools and CMake 3.25 or newer.

```sh
cmake -S . -B build
cmake --build build
open build/Meteoroids.app
```

The game speaks Italian. **"Nuova campagna"** starts the tutorial. The defence
of the Moon is still in the workshop: **"Debug"**, then **"Luna (difesa)"**.

| Key | What it does |
| --- | --- |
| Mouse | look around |
| W / S, A / D, E / Q | forward and back, left and right, up and down |
| Left click | fire |
| Esc | pause |

## Reading further

- [docs/GAME.md](docs/GAME.md): how the game plays, in every detail.
- [docs/BUILDING.md](docs/BUILDING.md): Windows, packages, tests, the models'
  viewer.
- [AGENTS.md](AGENTS.md): the rules the agent worked by.
- [CREDITS.md](CREDITS.md): what was not made by code, and whose it is.

## Rights

Copyright © 2026 Nuzzo Dev Studio. All rights reserved. You are welcome to
read the code and its history, and to build the game to try it. Please do not
reuse or redistribute the code, the name or the logo. The music and the sounds
belong to their authors, under their own licence.

The repository does not take contributions.
