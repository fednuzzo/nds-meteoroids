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
}

const FreeCamera& DebugScene::camera() const
{
    return camera_;
}

bool DebugScene::isMouseCaptured() const
{
    return mouseCaptured_;
}
