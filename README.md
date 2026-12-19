# Meteoroids

A three-dimensional take on the classic asteroid shooter, written in C++ for macOS.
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

Early stage: the game opens on a title screen, with twinkling stars flying
behind the name and a menu under it, moved with the arrow keys and confirmed with Enter.
"Nuova campagna" starts a campaign: first the choice of the level of
difficulty (Facile, Normale, Difficile, Estrema, always starting on
Normale as a suggestion; Esc goes back to the title), then the briefing of the first
mission, the tutorial, over the title's stars: "Congratulazioni!", the
mission's text, and "Inizia missione", with no way back. The mission is
played in a scene of its own, out of the debug scene, at the level chosen:
the ship, the sky, the spheres, the buoys and their markers, the reticle,
the shield and the score as in the debug scene, with the objectives' panel
on the left, but no defence sphere's circles, no info panel, no centre
marker and no test keys (Space, T,
N, R, M, Tab). Esc opens the pause menu ("Continua", "Opzioni", "Torna al
titolo"); there is no game over. The tutorial opens with "Guardati intorno",
then goes on with "Muoviti", "Spara", "Il primo meteoroide", "Lo scudo",
"Fuori dalla sfera di difesa" and "Difendi la sfera". Once the last one's
"Completato" has shown, the tutorial closes on a last screen over the
title's stars, like the briefing: "Addestramento completato!", a short
text and only "Torna al titolo" (Esc does nothing). As it opens, the music
stops for a victory jingle ("Victory" by astralsynthesizer, from Pixabay),
then the title's track starts again. Whenever a new objective comes,
the first one too, "Missione aggiornata!" shows in yellow above the reticle
for a moment, then turns into a small glowing ball that flies to the
objectives' panel, to draw the eye to it.
"Debug" opens a menu of maps, all played with the debug scene's tools: "Test",
the test bench where game elements are tried one at a time before they enter
the game, and one entry for each map being made; Esc goes back. "Luna
(difesa)" is the first map of defence: the Moon fills the lower part of the
view, 400 km below and as wide as it would truly look, pitted by craters of
every size, with the Earth over its horizon. Here the defence area is not a
sphere but a corridor, a cylinder of thin light blue lines that falls from the
upper left towards the Moon: the meteoroids all come down it from its top, a
wave of light running along it shows the way, and those that go out below its
foot have got past. It shows while meteoroids are coming. Those that got past
fall on the Moon, faster and faster, smaller and smaller, with fire behind
them; in reach they can still be hit. Where they land they blow up and leave a
crater with bright rays, larger for a larger meteoroid, red-hot for a while,
with the sound of a deep, far explosion. Here two larger kinds come too, huge
(200 metres) and colossal (400 metres, almost as wide as the corridor): slower, and so hard that they take 4
and 10 pairs of lasers to break, into two of the next size. Each hit lights up
the rock and opens red-hot cracks, so one sees how near it is to bursting; then
it scores 200 or 500 points. They do not budge on the shield: it is the ship
that is thrown off. "Opzioni" opens the options;
"Esci" closes the game. Esc does not close the game.

The options are reached from the title and from the pause menu. They have three
parts: "Grafica" (full screen ON or OFF, and the window's size: 1280x720,
1600x900, 1920x1080 or 2560x1440, those that fit on the screen) and
"Interfaccia" (what the debug scene shows: the sphere, the centre marker, the
panel, the stars, the sun, the planets, the ship, the reticle, the buoys, the objectives' panel
and the wind, each ON or OFF) and "Gioco" (the level of
difficulty: Facile, Normale, Difficile or Estrema, which says how many times a
meteoroid that is hit breaks apart). Esc goes back one level at a time. The options are
saved in `meteoroids-settings.json`, in your user folder at
`~/Library/Application Support/Meteoroids/` on the Mac (the same for the
app and the build) and in `%APPDATA%\Meteoroids\` on Windows, and read back the next time the game starts; delete the file to go
back to the defaults (everything ON, full screen, Normale). Options an older
version saved next to the game are brought over the first time.

The game starts in full screen, at the screen's own resolution. In a window
(see "Grafica" below) it opens at the size last chosen, 1280×720 at first,
and can be resized by dragging its edge, down to 640×360; the size dragged to
is remembered. Text, menus and the panel grow and shrink with the window's height;
a wider window shows more of the scene at the sides.

The menus click each time they are used: moving from one entry to another,
choosing or changing one, going back with Esc ("Click Button" by aceeldon,
from Pixabay). Background music plays over and over: "Future 8bit" by
boons_freak on the title's screens (title, choice of the level, briefing) and
"Retro Music" by kulakovka in the game's scenes (mission, debug scene), both
from Pixabay; moving from one to the other changes the track and starts it
from the beginning. When it starts, a small note with its title and author appears for a
few seconds in the bottom-right corner. Its credits and licence are in
[CREDITS.md](CREDITS.md).

In the bottom-left corner of the title screen the studio's badge stays in
view: the Nuzzo Dev Studio logo, the studio's name and its website. The logo
is the only image in the repository; it is the studio's trademark, with all
rights reserved (see [CREDITS.md](CREDITS.md)).

In the debug scene the player is a free-flying ship round the defence sphere,
radius 50, drawn as three wireframe circles: the sphere the meteoroids cross.
The ship can fly well beyond it, anywhere inside the exploration sphere of
radius 200, which it cannot leave; within 40 units of that edge a light blue
grid appears on it round the ship, sharper and sharper, so the edge never comes
as a surprise. Far-away
stars all round help to find one's bearings; they twinkle on the scene's
clock, so they stand still while its time is paused. The sun, up and to the
right of the first gaze, has no edge: a blinding heart that frays into flames,
streaming out of it all the time. Looking towards it dazzles, with a veil of
light and rays, the more the straighter one looks, and the less the more of it
is covered by a planet, a meteoroid or the ship. It is the only light of the scene; it lights the planets,
of four kinds. A rocky planet full of craters, a gas giant in bands and an icy
planet with cracks are made by code of two spheres, a smooth one and an uneven
one that rises above it, with a colour on each point. The Earth is a picture
worked out by code and laid on a smooth ball: deep seas, continents with their
climates, polar ice, veils and whirls of cloud, a thin blue edge of air and, by
night, the lights of the cities. Three to five of them, always the Earth among them, make a small system: each turns very
slowly on itself and goes very slowly round the centre on an orbit of its own,
and orbits never meet. Clouds, banks of soft puffs, veil the gas giant and
turn with it; one or two planets have a thin ring of dust,
never wide enough to reach another planet. They follow the scene's clock too.
Planets, sun and stars are backdrop: they all lie far beyond the exploration
sphere (planets between 480 and 1320 units from the centre, the sun at 1800,
the stars at 3200), large enough to look as they would nearer.
The player flies the NDS88, an explorer's ship made by code: a white arrowhead,
its cockpit at the point and its swept wings at the back, with two engines, their
fire always lit, and two long guns, glinting where it mirrors the sun. The view
is third person, from behind and above the ship, with all of it in sight. The
ship banks as it turns and dips or raises its tip as it goes forward or back,
then settles level; the view stays upright. A simple reticle marks where its
guns aim. The ship speeds up and slows down smoothly, gliding a little when the
keys are let go. As it moves, a "wind" of thin, faint streaks streams past the
other way, longer and clearer the faster it goes, and gone when it stops: fine
dust standing still in space, so that moving feels like moving. A left click fires a pair of red, glowing lasers from its guns towards what the
reticle covers, with a short flash at each muzzle and the sound of the shot
("Laser" by ahmed_abdulaal, from Pixabay), up to three pairs a second; each
laser flies four times the defence sphere's radius (200 units), past its edge, and
follows the scene's time. Meteoroids, each a lump of rock of its own,
come from far away, fading in, and fly straight through the defence sphere
(more of them, and more often, at a harder level: one large every 5 seconds
and at most 10 at Facile, up to one every 2 seconds and 32 at Estrema; about one
in seven heads straight for the ship, so standing still is not safe, and the
farther the ship strays from the defence sphere the more of them do, up to one
in two at the edge of the exploration sphere; none is ever born near the ship,
and each fades in and out with its distance from the ship, never in a blink);
those that come out the other side have got past, and the panel counts them,
then they fade away far off. A laser that touches a meteoroid vanishes, and the
meteoroid breaks into two of the next size down, flying off on either side of
its way, as many times as the level of difficulty says; the last size of the
level, hit, simply vanishes; every hit sounds an explosion ("Medium Explosion"
by freesound_community, from Pixabay). The panel counts the meteoroids
destroyed too.
Every meteoroid hit scores the points of its size, large 50, medium 100,
normal 150, small 200, tiny 250, half of them while the ship is out of the
defence sphere; the score shows top right like an old arcade, eight digits
from 00000000, always, and R sets it back to zero.
Two meteoroids that touch bounce off each other, whole: the larger turns less,
the smaller more, and each flies on at the speed of its size.
The ship has a shield, a see-through bubble, clear in its middle and brighter at its rim, that guards it only while fully
charged: a meteoroid that touches it bounces off, the bubble flares pale blue
and is spent, then it charges again with the scene's time, in 5, 10, 15 or 30
seconds from Facile to Estrema, but only while the ship is inside the defence
sphere: out of it the charge holds where it is. The panel shows its charge, and a small shield
icon beside the reticle is green while it is charged and goes from red to
yellow while it charges; out of the defence sphere a yellow triangle with a
black exclamation mark beside it warns that the shield will not charge.
Out there, the defence sphere's centre becomes a target to find: when it is
within the view, a light blue diamond marks it right where it is on the
screen; when it is not, a small light blue arrow circling the reticle points
the way to turn. Either way the distance is written beside it. The defence
sphere's three circles also grow bolder the farther the ship is, so it is easy
to spot even from the edge.
Without its shield, a meteoroid that touches the ship destroys it and bounces
off whole: the ship vanishes in an orange flash, with the sound of the
explosion, and some two seconds later it
comes back at the centre of the sphere with its shield charged, once no
meteoroid is near the centre. The panel counts how many times it was
destroyed; R brings it back at once.
Four buoys, the markers of the tutorial to come, wait 30 units from the start:
to the left, to the right, above and behind. Each is a small wireframe
octahedron, glowing and slowly turning, yellow until it is found: keep the
reticle on it for a second and it turns green on the way, and stays green.
One the reticle leaves too soon goes back to yellow; R makes them all
yellow again. Each buoy not found yet is a target, marked in yellow like the
defence sphere's centre is in light blue: a diamond on it when it is in
view, an arrow round the reticle when it is not, with its distance.
Three rings, thin wireframe doughnuts, wait ahead of the start: one straight
ahead, one to the side and one higher up. They are flown through in order:
only the next one shows, yellow and marked as a target; passed, it turns
green and the next appears. R makes them yellow again; the "Boe" option
shows and hides them with the buoys. Three aliens wait to the left of the
rings, well apart from each other: little pixel monsters of our own, drawn as a wireframe with some
thickness and slowly turning, hit with the lasers in order; only the next
one shows, yellow and marked as a target, and once hit it turns green and
the laser vanishes. R makes them yellow again, and the "Boe" option shows
and hides them too. A buoy found, a ring flown through and an alien hit
sound a ding ("Ding" by freesound_community, from Pixabay). A bonus waits
ahead, below the way to the first ring: a light blue wireframe coin spinning
on itself, with a 3D shield in its middle, marked as a target in its colour.
Flying into it takes it, with a ding: it fills the shield at once, with its
blue flash. R puts it back. On the left, under the info panel (or in its place when it is
off), the objectives' panel shows a trial objective: its name in yellow,
"Guardati intorno", what to do in white, "Individua i 4 indicatori muovendo
il mouse", the count of the buoys found so far, and "Completato" in green
once all four are found.
M starts the tutorial in the scene: the scene goes back to how it was on
entering, the meteoroids go away and the first micro mission begins,
"Guardati intorno": the ship can only look round (it neither moves nor
fires, and no meteoroid comes), and the panel counts the four buoys as they
are found. Once all four are, "Completato" shows for two seconds and the
second begins where the ship is, "Muoviti": the ship now moves, but still
neither fires nor meets meteoroids, and flies through three rings in turn,
ahead (W), to the side (A/D) and higher up (E/Q), the panel counting them
as "Indicatori raggiunti". Then comes "Spara", again where the ship is:
now it fires too, still without meteoroids, and hits the three aliens one at
a time, counted as "Bersagli colpiti". Then "Il primo meteoroide": a large
meteoroid shows 35 units ahead of the ship and drifts slowly across its view;
it and its pieces, slow too, are destroyed to the last one, as many hits as
the campaign's level makes (Facile 3, Normale 7, Difficile 15, Estrema 31),
each piece still whole marked in yellow and counted as "Frammenti distrutti"
with a ding. Then "Lo scudo": with the shield charged, a large meteoroid is
born 40 units ahead and heads straight for the ship, which cannot fire; the
shield turns it away (the first of two steps, "Passi completati"), and a
shield recharge shows 15 units away, ahead and higher up, off the
meteoroid's way: taking it is the second step. A meteoroid dodged goes by,
and another one comes. Then "Fuori dalla sfera di difesa": the shield is
spent, and a ring waits 60 units from the defence sphere's centre, out of
it, straight ahead; flying out through it is the first step, and outside the
shield holds its charge, with its warning beside the reticle. Back inside,
following the light blue marker, is the second, and the shield charges
again. Last, "Difendi la sfera": the true stream of meteoroids at the
campaign's level, with the shield and the score as ever; ten meteoroids hit,
of any size, each with a ding ("Meteoroidi colpiti"); here the defence
sphere shows as a fine, faint light blue grid. After it the tutorial
stays on "Completato" in the debug scene. R ends the tutorial.
A panel shows the camera's
position and gaze, the frame rate and the keys; the scene's time can be
paused, slowed down or moved on one frame at a time. Esc opens the pause
menu ("Continua", "Opzioni", "Torna al titolo"): while it is open the scene
stands still.

## Debug scene keys

| Key | What it does |
| --- | --- |
| W / S | move forward / back |
| A / D | move left / right |
| E / Q | move up / down |
| Mouse | look around |
| Left click | fire a pair of lasers, one from each gun; up to three pairs a second |
| Tab | capture or release the mouse |
| Space | pause or resume the scene's time |
| T | slow motion on or off |
| N | one frame on, while paused |
| R | put the camera and the time back as they started, and take the lasers away (not the options); ends the tutorial |
| M | start the tutorial |
| Esc | pause menu: Continua, Opzioni, Torna al titolo (arrows and Enter); in the options, back one level |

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

- `Meteoroids-0.9-macos-arm64.dmg`, for a Mac (macOS 26.0 or later, Apple
  Silicon): open it and drag Meteoroids onto Applications. The app is signed
  with a local signature, not by an Apple developer account, so the first
  time macOS refuses to open it: open System Settings → Privacy & Security,
  and under "Security" choose "Open Anyway" for Meteoroids (or, in a
  terminal, `xattr -dr com.apple.quarantine /Applications/Meteoroids.app`).
  From then on it opens with a double-click.
- `Meteoroids-0.9-windows-x64.zip`, for a Windows PC (Windows 10 or later,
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

## Contributing

This repository is a showcase and is not open to outside contributions for now.
You are welcome to read the code and the history.
