#include "debug_scene.h"

DebugScene::DebugScene(const DebugToggles& options)
    : toggles_(options)
{
}

DebugSceneRequest DebugScene::update(const DebugSceneInput& input, float seconds)
{
    if (optionsMenuOpen_) {
        // The scene stands still: only the options menu listens to the keys.
        if (optionsMenu_.update(input.menu, toggles_) == OptionsChoice::Back) {
            optionsMenuOpen_ = false;
        }
        return DebugSceneRequest::None;
    }

    if (pauseMenu_.isOpen()) {
        // The scene stands still: only the menu listens to the keys.
        const PauseChoice choice = pauseMenu_.update(input.menu);
        if (choice == PauseChoice::OpenOptions) {
            optionsMenu_.open(toggles_);
            optionsMenuOpen_ = true;
        }
        if (choice == PauseChoice::BackToTitle) {
            return DebugSceneRequest::BackToTitle;
        }
        return DebugSceneRequest::None;
    }

    if (input.menu.back) {
        // Esc: the scene stops from this frame on.
        pauseMenu_.open();
        return DebugSceneRequest::None;
    }

    if (input.reset) {
        // Nothing else happens in this frame: the scene starts again clean.
        reset();
        return DebugSceneRequest::None;
    }

    if (input.toggleMouse) {
        mouseCaptured_ = !mouseCaptured_;
    }

    CameraInput cameraInput = input.camera;
    if (!mouseCaptured_) {
        // A free mouse is for leaving the window, not for looking around.
        cameraInput.lookRight = 0.0f;
        cameraInput.lookUp = 0.0f;
    }
    camera_.update(cameraInput, seconds);

    // The player cannot leave the sphere: a step past its edge is brought
    // back onto it, so pushing against the edge slides along it.
    camera_.setPosition(keepInside(bounds_, camera_.position()));

    // The scene's own time. Nothing follows it yet: the elements under test
    // will move by the seconds it returns.
    if (input.togglePause) {
        clock_.togglePause();
    }
    if (input.toggleSlowMotion) {
        clock_.toggleSlowMotion();
    }
    if (input.stepFrame) {
        clock_.requestStep();
    }
    clock_.advance(seconds);
    return DebugSceneRequest::None;
}

void DebugScene::reset()
{
    camera_ = FreeCamera{};
    clock_ = SceneClock{};
}

const SceneClock& DebugScene::clock() const
{
    return clock_;
}

const DebugToggles& DebugScene::toggles() const
{
    return toggles_;
}

const std::vector<DistantStar>& DebugScene::distantStars() const
{
    return distantStars_;
}

const FreeCamera& DebugScene::camera() const
{
    return camera_;
}

const BoundsSphere& DebugScene::bounds() const
{
    return bounds_;
}

const PauseMenu& DebugScene::pauseMenu() const
{
    return pauseMenu_;
}

const OptionsMenu& DebugScene::optionsMenu() const
{
    return optionsMenu_;
}

bool DebugScene::isOptionsMenuOpen() const
{
    return optionsMenuOpen_;
}

bool DebugScene::isMouseCaptured() const
{
    return mouseCaptured_ && !pauseMenu_.isOpen();
}
