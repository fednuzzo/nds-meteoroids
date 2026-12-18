#include "wind_view.h"

#include "game/ship_view_point.h"

#include "raylib.h"
#include "rlgl.h"

#include <cmath>

namespace {

constexpr Color streakColour{205, 225, 255, 255}; // white, a touch of blue
// How wide a streak is on the screen, as part of the view's height: about
// one pixel in a window 720 high, and in proportion in a larger one (ADR-9).
// A plain line would be one pixel whatever the screen: hardly there on a
// fine one.
constexpr float widthOnScreen = 1.2f / 720.0f;

} // namespace

void drawWind(const std::vector<WindStreak>& streaks, Vec3 eye)
{
    if (streaks.empty()) {
        return;
    }
    // At distance 1 the view is this tall, so this is how wide a streak
    // must be there; farther away, as many times more.
    const float viewHeight = 2.0f * std::tan(0.5f * ship_view::verticalFieldOfViewDegrees * DEG2RAD);
    const float halfWidth = 0.5f * widthOnScreen * viewHeight;

    // What was drawn so far goes first, then the streaks without leaving a
    // mark of their depth, so nothing drawn later is hidden by them.
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for (const WindStreak& streak : streaks) {
        const Vec3 sight = streak.head - eye;
        const Vec3 side = normalized(cross(streak.tail - streak.head, sight)) * (halfWidth * length(sight));
        const auto alpha = static_cast<unsigned char>(255.0f * streak.opacity);
        auto corner = [](Vec3 at, unsigned char opacity) {
            rlColor4ub(streakColour.r, streakColour.g, streakColour.b, opacity);
            rlVertex3f(at.x, at.y, at.z);
        };
        corner(streak.head - side, alpha);
        corner(streak.head + side, alpha);
        corner(streak.tail + side, 0);
        corner(streak.head - side, alpha);
        corner(streak.tail + side, 0);
        corner(streak.tail - side, 0);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
