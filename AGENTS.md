# AGENTS.md

Guide for any coding agent working in this repository. One set of instructions,
whichever agent reads it. `CLAUDE.md` only imports this file: rules go here.

The same rules live in Quasar as the project constitution (`CST-1`), in
Italian. The two must say the same thing: whoever changes one updates the other.

## What this is

Meteoroids is a small asteroid shooter in three dimensions, in C++ for macOS. It is a
public demonstration of an agent and a person working together, tracked in
Quasar as project `NDS-METEOR`. Keep it small and readable: someone who does
not program should be able to follow what each change does from its issue
title.

## Game rules

- **The baseline is the classic genre.** Unless an issue says otherwise, the
  game follows, in concept, the rules of the classic arcade *Asteroids*. It is
  a reference for the mechanics, not a copy: never reuse the original's name,
  art, sounds or levels.
- The baseline, as it applies here: the ship rotates, thrusts and keeps its
  inertia, slowing down very gently on its own; shots fly straight, vanish
  after a short time, and only a few are in flight at once; a large rock hit
  splits into two medium ones, a medium one into two small ones, a small one
  disappears; large 20 points, medium 50, small 100; 3 lives at the start and
  one more every 10,000 points; touching a rock costs a life and the ship
  comes back at the centre once the space around it is clear; a cleared field
  brings a new, larger wave; whatever leaves one side comes back from the
  opposite side; now and then an enemy saucer passes and shoots; hyperspace is
  an emergency jump to a random place, with a risk.
- **A rule changes only through an issue that says so.** Once that issue is
  closed, the new rule is written in the constitution's list of deviations in
  force, with the issue key. Whatever is not in that list follows the baseline.
- Deviations in force (starting decisions of the project):
  - The play space is three-dimensional and rocks come from every direction.
    The view is third person, from behind and above the ship, all of it in
    sight (`NDS-METEOR-119`; at the start of the project it was from the
    cockpit). The lasers go where the reticle is seen to be, as far as what
    it covers.
  - The ship is the NDS88 (`NDS-METEOR-119`), the explorer's ship one starts
    with: an arrowhead, neither sturdy nor powerful. Other ships may come.
  - Graphics made by code: see "Look" below.
  - Background music from files, with their credits: one track on the
    title's screens, another in the game's scenes (`NDS-METEOR-29`,
    `NDS-METEOR-74`): see "Look" below.
  - Sound effects from files, with their credits: the click of the menus
    (`NDS-METEOR-73`), the shot of the lasers (`NDS-METEOR-77`), the
    explosions (`NDS-METEOR-78`), the ding of an indicator reached
    (`NDS-METEOR-79`) and the jingle of a victory (`NDS-METEOR-90`): see
    "Look" below.
  - The studio's logo as an image on the title screen, with its credits
    (`NDS-METEOR-31`): see "Look" below.
  - The meteoroids cross the play space (`NDS-METEOR-50`, `NDS-METEOR-52`):
    they are born outside the defence sphere, fly straight through it and,
    once out on the far side, have got past (only if they had been inside).
    Nothing comes back in from the opposite side. The player's aim is to let
    as few as possible get past.
  - Five sizes and levels of difficulty (`NDS-METEOR-49`, `NDS-METEOR-51`,
    `NDS-METEOR-52`): large, medium, normal, small, tiny, the smaller the
    faster. A meteoroid hit breaks into two of the next size down as many
    times as the level says (Facile 1, Normale 2, Difficile 3, Estrema 4);
    the last size of the level, hit, vanishes.
  - Meteoroids that touch bounce off each other, whole (`NDS-METEOR-55`).
  - The shield (`NDS-METEOR-56`, `NDS-METEOR-53`): while fully charged it
    turns a meteoroid away and is spent; it charges again in 5, 10, 15 or 30
    seconds as the level says. Only without it does a meteoroid destroy the
    ship, which then comes back at the centre once the space round it is
    clear.
  - A steady stream instead of waves (`NDS-METEOR-57`): a large meteoroid is
    born every 5, 4, 3 or 2 seconds, with at most 10, 18, 24 or 32 large ones
    at once, as the level says; about 15% of them head straight for the ship.
  - Two spheres (`NDS-METEOR-59`, `NDS-METEOR-65`): the defence sphere
    (radius 50) is what the meteoroids cross and the player defends; the ship
    flies freely in the much larger exploration sphere round it (radius 200),
    whose edge warns with a grid before the ship gets there. Planets, sun and
    stars are backdrop, far beyond it (`NDS-METEOR-60`).
  - Staying near the defence sphere pays (`NDS-METEOR-61`, `NDS-METEOR-62`,
    `NDS-METEOR-66`):
    the shield charges only inside it; the farther out the ship, the more
    meteoroids head for it, from 15% inside up to 50% at the edge; no
    meteoroid is born near the ship; a hit scores only half out of it.
  - Finding the way (`NDS-METEOR-63`): out of the defence sphere its centre
    is a target, marked on the screen when in view and pointed at by an
    arrow round the reticle when not, with the distance beside it. In the
    debug scene the sphere's circles grow bolder from afar; a mission does
    not draw them (`NDS-METEOR-72`), but in the phases that show it the
    defence sphere is a fine see-through grid, for now in "Difendi la
    sfera" of the tutorial (`NDS-METEOR-91`).
  - The maps of defence (`NDS-METEOR-109`, `NDS-METEOR-114`), for now "Luna
    (difesa)" in the "Debug" menu: a world to protect lies below, and the
    defence area is not the sphere but a corridor, a cylinder that falls
    towards that world. The meteoroids all come from over its top, and those
    that go out below its foot have got past. Inside it the shield charges
    and the hits score in full, as in the defence sphere. It shows while
    meteoroids are coming. Those that got past fall on the world, where they
    can still be hit while in reach, blow up and leave a crater as large as
    their size says (`NDS-METEOR-110`).
  - Two hard sizes in the maps of defence only (`NDS-METEOR-115`): huge (200
    metres, speed 6) and colossal (400 metres, speed 4). They break at any
    level after 4 and 10 hits, a pair of lasers counting as one, into two of
    the next size down (huge, then large), with red-hot cracks that show the
    harm; they score 200 and 500 points when they break. One in six born is
    huge; a colossal one comes now and then, never two at once. On the shield
    they do not budge: the ship is thrown off, unharmed. The others do not
    bounce back up off them but slide round and go on down; a destroyed ship
    comes back at the nearest clear place along the corridor, if they keep
    the centre busy.
  - The score (`NDS-METEOR-66`): every meteoroid a laser hits scores by its
    size, large 50, medium 100, normal 150, small 200, tiny 250, half of it
    while the ship is out of the defence sphere. It shows top right like an
    old arcade, eight digits from 00000000.
  - The bonuses (`NDS-METEOR-85`): a wireframe coin spinning on itself with
    a 3D symbol in its middle, in the colour of its kind; the ship takes it
    by flying into it, and shooting it does nothing. The shield recharge, a
    light blue shield in the coin, fills the shield at once. When bonuses
    show up in the game is still to be decided.
  - The campaign opens with a tutorial (`NDS-METEOR-67`, `NDS-METEOR-68` to
    `NDS-METEOR-91`): "Nuova campagna", the choice of the level, a briefing,
    then seven micro missions, each with its objective: looking round,
    moving, shooting, the first meteoroid, the shield, out of the defence
    sphere and defending the sphere. There is no game over: a destroyed ship
    comes back at the centre. A last screen closes it, with a victory
    jingle, and goes back to the title.
- Still to be decided, so still the baseline: the lives and the rest of the
  campaign after the tutorial.

## Look

- Everything on screen is built by code with simple maths: polygons, lines and
  basic solids (polyhedra, irregular spheres and the like).
- There is no art department: no 3D models, textures or images go into the
  repository unless an issue decides so.
- One image only: the studio's logo, shown on the title screen, a transparent
  PNG in `assets/images/` converted from the studio's official vector logo
  (decided in `NDS-METEOR-31`, ADR-11). Every other image stays out of the
  game; the README's pictures, drawn by the game itself, are in
  `docs/images/` and never go into the packages (`NDS-METEOR-120`).
- The app's icon is drawn by code while the game is built
  (`tools/make_icon.cpp`, from `src/game/app_icon`): a meteoroid in glowing
  wireframe over a dark sky with a few stars, in macOS's rounded square. The
  same picture is the icon of `Meteoroids.exe` on Windows, as a `.ico` drawn
  by the Mac's tool (`NDS-METEOR-102`). Its pictures stay in the build
  folder; none goes into the repository (`NDS-METEOR-97`).
- Sound: background music plays over and over, MP3s kept in `assets/music/`
  and read by streaming: one track on the title's screens (title, choice of
  the level, briefing), another in the game's scenes (mission, debug scene);
  moving between them changes the track and starts it again (decided in
  `NDS-METEOR-29` and `NDS-METEOR-74`, ADR-10).
  The menus click when used (moving, choosing, changing, going back), a
  short MP3 kept in `assets/sounds/` and loaded whole (decided in
  `NDS-METEOR-73`, ADR-13). Each pair of lasers fired sounds a shot, a short
  MP3 kept in `assets/sounds/` too (decided in `NDS-METEOR-77`, ADR-13).
  A meteoroid hit by a laser and the ship destroyed sound an explosion,
  another short MP3 in `assets/sounds/` (decided in `NDS-METEOR-78`,
  ADR-13); a meteoroid that falls on the world below sounds the same one,
  deeper and quieter, louder the larger it is (`NDS-METEOR-110`). A buoy found and a ring flown through sound a ding, a short MP3
  in `assets/sounds/` as well (decided in `NDS-METEOR-79`, ADR-13). A
  victory screen, for now the one that closes the tutorial, plays a jingle
  once, another short MP3 in `assets/sounds/`, while the background music
  waits; then the screen's track starts again (decided in `NDS-METEOR-90`,
  ADR-13). Other sounds are not decided yet.
- The two music tracks, the menus' click, the lasers' shot, the explosion,
  the ding, the victory jingle and the logo are the only files in the
  repository not made by
  code. Every such file has its title, author, source
  and licence in `CREDITS.md`.

## Stack

- C++20, built with CMake.
- raylib for the window, 3D drawing and input.
- Targets: macOS 26.0 or later on Apple Silicon, built as an app,
  `Meteoroids.app`, with the files not made by code inside it
  (`Contents/Resources`) (`NDS-METEOR-95`); and Windows x64,
  `Meteoroids.exe` with `assets/` next to it, built on the Mac with
  MinGW-w64 and `cmake/mingw-w64-x86_64.cmake` in `build-windows/`
  (`NDS-METEOR-100`, ADR-14). The tests run on the Mac; the Windows build is
  tried by hand on a Windows PC. Do not add other platforms unless an issue
  asks.
- Test framework and any other dependency: decided in an issue, never added silently.

## Shape of the code

- **Game logic and drawing are separate.** Movement, collisions, splitting of
  rocks and score live in plain C++ with no raylib calls, so they run in
  automated tests without opening a window. Drawing and input stay thin.
- Code, identifiers and comments are in English. Issue texts are in Italian.
- Prefer a few small files over one large one. No clever tricks: readable first.
- **New elements go through the debug scene first.** Every new element of the
  game (ship, rocks, shots…) is first placed and tried in the debug scene. It
  enters the main flow of the game only through an issue that says so. The
  debug scene arrives with `NDS-METEOR-5`.

## Branches and versions

- `main` holds the released versions, each with its tag `release-<version>`
  (for example `release-0.2`), the name Quasar's version flow uses. Version
  0.1, released before this rule, is tagged `v0.1`. Nothing reaches `main`
  without a person's say.
- `develop` is the development branch, configured as such in Quasar.
- Each version has its own branch, `develop-<version>` (for example
  `develop-0.2`), cut from `develop`.
- Issue branches are cut from their version's branch, with the name Quasar
  proposes, and go back into it when the issue is finished.
- One exception from the past: `develop-0.1` was cut from `main`, because
  `develop` did not exist yet.

## The packages

`scripts/packages.sh` makes both packages and copies them into `dist/`
(`NDS-METEOR-103`); `cmake --build <folder> --target package` makes either
one in its build folder. Neither ever goes into the repository.

- For the Mac, `Meteoroids-<version>-macos-arm64.dmg` (CPack's DragNDrop,
  no new dependency): the app, signed with a local signature
  (`codesign --sign -`, no Apple account), and a link to Applications
  (`NDS-METEOR-98`). On another Mac macOS asks once to allow it (System
  Settings → Privacy & Security → Open Anyway).
- For Windows, `Meteoroids-<version>-windows-x64.zip` (CPack's ZIP, no new
  dependency): one folder, `Meteoroids`, with `Meteoroids.exe` and its
  `assets`. It is not signed: the first time Windows SmartScreen asks to
  confirm ("More info" → "Run anyway").

`docs/BUILDING.md` says how to open both.

## Releasing a version

`main` is a protected line in Quasar: it moves only to a commit a person has
authorized.

1. When the version is finished, `develop` moves forward to the version's
   branch (`develop-<version>`).
2. The preflight (`NDS-METEOR-93`): ask Quasar for a test run token on the
   commit at the tip of `develop` (`start_test_run` without an issue), then
   run `scripts/preflight.sh <sha>` with `QUASAR_TEST_RUN_URL` and
   `QUASAR_TEST_RUN_TOKEN` set. It builds that commit from scratch, runs the
   tests and reports them to Quasar itself. Nobody reports a result by hand.
3. Only with a green preflight, ask Quasar to promote `develop` to `main`
   (`request_promotion`): the request shows the preflight.
4. A person authorizes the promotion in Quasar's web app. Never push to
   `main` while the request is still waiting.
5. Only then `main` moves forward to exactly the authorized commit, the
   commit gets the tag `release-<version>`, and the version is marked as
   released in Quasar.

## How work is done

- **Every piece of work starts from an issue** of `NDS-METEOR`, unless a person
  explicitly decides otherwise.
- **One issue, one branch.** The branch name comes from Quasar's proposal for
  the issue, and it is cut as "Branches and versions" says. Never work
  directly on `main`.
- Name the issue key (for example `NDS-METEOR-3`) in every commit subject.
- Before editing, read the constitution, the issue, its plan and its context
  map in Quasar.
- Record and verify a fresh `pre_analysis` for the issue, then move it to
  `IN_PROGRESS` before the first edit, as Quasar's own instructions say.
- If the issue has a plan, carry it out one step at a time with `plan_step`.
  Never improvise around a step that does not hold: report it as blocked.
- Run the tests before asking for review. Report what you ran and what it printed.
- Only a person can confirm a game feels right to play. Do not claim it does:
  say what you checked and what is left for a human to try.
- An issue is closed as `DONE` only with a resolution.
- Never rewrite the history of `main`. Never push to `main` without a person's say.

## What never goes in this repository

This repository is public. No credentials, tokens or keys. No customer data.
No internal notes of Nuzzo Dev Studio beyond what a public demonstration needs.
