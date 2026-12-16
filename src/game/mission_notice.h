#pragma once

// The notice of a new objective (Federico's decision, NDS-METEOR-82): when
// a micro mission starts, "Missione aggiornata!" shows above the reticle
// for a moment, then turns into a small glowing ball that flies to the
// objectives' panel, so the eye follows it to the new objective.
// Plain C++: no raylib here, so it can be tested without a window.

namespace mission_notice {
constexpr const char* text = "Missione aggiornata!";
// The writing fades in over this many seconds...
constexpr float fadeInSeconds = 0.2f;
// ...and shows this long in all before it turns into the ball...
constexpr float showSeconds = 1.6f;
// ...which then flies to the panel in this long.
constexpr float flySeconds = 0.7f;
// In pixels of a window 720 high (ADR-9): the writing's size, how far its
// middle stands above the reticle's middle, and the ball's radius.
constexpr int fontSize = 26;
constexpr int aboveReticle = 40;
constexpr int ballRadius = 7;
} // namespace mission_notice

// A point on the screen, in pixels from the top-left corner.
struct ScreenPoint {
    float x = 0.0f;
    float y = 0.0f;
};

enum class NoticePhase {
    Hidden,  // nothing to show
    Writing, // "Missione aggiornata!" above the reticle
    Flying,  // the ball on its way to the panel
};

class MissionNotice {
public:
    // Shows the notice from the start, even if one is still under way.
    void start();
    // Moves it on by `seconds` of real time.
    void update(float seconds);
    // Nothing shown any more.
    void stop();

    NoticePhase phase() const;
    // How solid the writing is: rising from 0 to 1 as it fades in.
    float textOpacity() const;
    // How far along its way the ball is, from 0 to 1, starting and arriving
    // gently.
    float flight() const;

private:
    bool running_ = false;
    float seconds_ = 0.0f; // since it started
};

// Where the ball is when it has gone `flight` of the way from `from` (where
// the writing was) to `to` (the objectives' panel).
ScreenPoint noticeBallAt(ScreenPoint from, ScreenPoint to, float flight);
