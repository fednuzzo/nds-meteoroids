#include "scene_clock.h"

void SceneClock::togglePause()
{
    paused_ = !paused_;
    stepRequested_ = false;
}

void SceneClock::toggleSlowMotion()
{
    slowMotion_ = !slowMotion_;
}

void SceneClock::requestStep()
{
    if (paused_) {
        stepRequested_ = true;
    }
}

float SceneClock::advance(float realSeconds)
{
    float sceneSeconds = 0.0f;

    if (paused_) {
        if (stepRequested_) {
            sceneSeconds = stepSeconds;
            stepRequested_ = false;
        }
    } else {
        sceneSeconds = slowMotion_ ? realSeconds * slowMotionFactor : realSeconds;
    }

    elapsedSeconds_ += sceneSeconds;
    return sceneSeconds;
}

bool SceneClock::isPaused() const
{
    return paused_;
}

bool SceneClock::isSlowMotion() const
{
    return slowMotion_;
}

float SceneClock::elapsedSeconds() const
{
    return elapsedSeconds_;
}
