#pragma once

#include "debug_toggles.h"
#include "difficulty.h"
#include "flight.h"
#include "menu.h"
#include "mission.h"
#include "objective_panel.h"
#include "pause_menu.h"

// What the player does in a mission in one frame.
struct MissionSceneInput {
    CameraInput camera; // moving and looking round
    bool fire = false;  // left click: a pair of lasers
    MenuInput menu;     // Esc, arrows and Enter: the pause menu
};

// What the mission asks of the game after a frame.
enum class MissionSceneRequest {
    None,        // stay in the mission
    BackToTitle, // "Torna al titolo" was chosen in the pause menu
    OpenOptions, // "Opzioni" was chosen: the game opens the options over it
    Completed,   // the last micro mission is done and its "Completato" has shown
};

// The scene of a mission (Federico's decisions, NDS-METEOR-67, -72): where
// the campaign is played, out of the debug scene. The flight
// (src/game/flight) with the mission under way at the campaign's level, the
// objectives' panel on the left and the pause menu. No test tools: the
// scene's time is real time, nothing pauses or slows it but the pause menu,
// and there is no R, M or Tab: the mouse is held while the pause menu is
// closed. There is no game over: a destroyed ship comes back at the centre.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/mission_scene_view.
class MissionScene {
public:
    // What a mission shows: everything but the debug scene's own aids, the
    // defence sphere's circles, the centre marker and the info panel.
    static DebugToggles shown();

    // A mission to be played in `map` (src/game/space_map).
    explicit MissionScene(SpaceMap map);

    // Starts `mission` from the start at `difficulty`: the ship at the
    // centre, the pause menu closed.
    void start(Mission mission, Difficulty difficulty);

    // Advances the mission by `seconds` of real time with this frame's input.
    MissionSceneRequest update(const MissionSceneInput& input, float seconds);

    const Flight& flight() const;
    const PauseMenu& pauseMenu() const;
    // What the objectives' panel shows: the micro mission under way.
    Objective objective() const;
    Difficulty difficulty() const;
    // The mouse turns the ship while the pause menu is closed.
    bool isMouseCaptured() const;

private:
    Flight flight_;
    Difficulty difficulty_ = Difficulty::Normal;
    PauseMenu pauseMenu_;
};
