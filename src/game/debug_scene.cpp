#include "debug_scene.h"

void DebugScene::update(const DebugSceneInput& input, float seconds)
{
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
}

const FreeCamera& DebugScene::camera() const
{
    return camera_;
}

const BoundsSphere& DebugScene::bounds() const
{
    return bounds_;
}

bool DebugScene::isMouseCaptured() const
{
    return mouseCaptured_;
}
