#include "mission_scene.h"

#include <utility>

DebugToggles MissionScene::shown()
{
    DebugToggles toggles;
    toggles.boundsSphere = false;
    toggles.centreMarker = false;
    toggles.infoPanel = false;
    toggles.wind = false; // still tried out in the debug scene (NDS-METEOR-104)
    return toggles;
}

void MissionScene::start(Mission mission, Difficulty difficulty)
{
    difficulty_ = difficulty;
    pauseMenu_ = PauseMenu{};
    flight_.reset();
    flight_.startMission(std::move(mission));
}

MissionSceneRequest MissionScene::update(const MissionSceneInput& input, float seconds)
{
    if (pauseMenu_.isOpen()) {
        // The mission stands still: only the menu listens to the keys.
        const PauseChoice choice = pauseMenu_.update(input.menu);
        if (choice == PauseChoice::OpenOptions) {
            return MissionSceneRequest::OpenOptions;
        }
        if (choice == PauseChoice::BackToTitle) {
            return MissionSceneRequest::BackToTitle;
        }
        return MissionSceneRequest::None;
    }

    if (input.menu.back) {
        pauseMenu_.open();
        return MissionSceneRequest::None;
    }

    FlightInput flightInput;
    flightInput.camera = input.camera;
    flightInput.fire = input.fire;
    // In a mission the scene's time is real time.
    flight_.update(seconds, seconds, flightInput, difficulty_);
    const auto& director = flight_.missionDirector();
    if (director && director->finished()) {
        return MissionSceneRequest::Completed;
    }
    return MissionSceneRequest::None;
}

const Flight& MissionScene::flight() const
{
    return flight_;
}

const PauseMenu& MissionScene::pauseMenu() const
{
    return pauseMenu_;
}

Objective MissionScene::objective() const
{
    if (flight_.missionDirector()) {
        return flight_.missionDirector()->objective();
    }
    return Objective{};
}

Difficulty MissionScene::difficulty() const
{
    return difficulty_;
}

bool MissionScene::isMouseCaptured() const
{
    return !pauseMenu_.isOpen();
}
