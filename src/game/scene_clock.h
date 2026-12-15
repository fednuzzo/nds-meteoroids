#pragma once

// The time of the debug scene: the clock the elements under test will follow.
// It can be paused, slowed down, and moved on one frame at a time, so what
// happens can be watched calmly. The camera does not follow it: the player
// can still move while the scene's time is stopped.
// Plain C++: no raylib here, so it can be tested without a window.
class SceneClock {
public:
    static constexpr float slowMotionFactor = 0.25f;  // a quarter of the speed
    static constexpr float stepSeconds = 1.0f / 60.0f; // one frame

    void togglePause();
    void toggleSlowMotion();
    // Moves the scene's time on by one frame at the next `advance`. Only while
    // paused: otherwise it does nothing.
    void requestStep();

    // Turns `realSeconds` of real time into seconds of scene time, and adds
    // them to the total.
    float advance(float realSeconds);

    bool isPaused() const;
    bool isSlowMotion() const;
    // All the scene time that has passed so far.
    float elapsedSeconds() const;

private:
    bool paused_ = false;
    bool slowMotion_ = false;
    bool stepRequested_ = false;
    float elapsedSeconds_ = 0.0f;
};
