#include "corridor_view.h"

#include "game/ship_view_point.h"

#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr Color lineColour{115, 190, 255, 255}; // the interface's light blue
// How wide a line is on the screen, as part of the view's height: in
// proportion to the window (ADR-9), never a bare pixel of a fine screen.
constexpr float widthOnScreen = 1.3f / 720.0f;

} // namespace

void drawCorridor(const DefenceCorridor& corridor, float strength, float sceneSeconds, Vec3 eye)
{
    if (strength <= 0.0f) {
        return;
    }
    // At distance 1 the view is this tall, so this is how wide a line must
    // be there; farther away, as many times more.
    const float viewHeight = 2.0f * std::tan(0.5f * ship_view::verticalFieldOfViewDegrees * DEG2RAD);
    const float halfWidth = 0.5f * widthOnScreen * viewHeight;

    // Without leaving a mark of their depth, so that they hide nothing.
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    for (const CorridorStretch& stretch : corridorStretches(corridor, sceneSeconds)) {
        const Vec3 fromSight = stretch.from - eye;
        const Vec3 toSight = stretch.to - eye;
        const Vec3 side = cross(stretch.to - stretch.from, fromSight);
        if (length(side) < 1e-4f) {
            continue; // seen end on
        }
        const Vec3 across = normalized(side) * halfWidth;
        const Vec3 fromSide = across * length(fromSight);
        const Vec3 toSide = across * length(toSight);
        const auto alpha =
            static_cast<unsigned char>(255.0f * std::min(1.0f, strength * stretch.opacity));
        auto corner = [alpha](Vec3 at) {
            rlColor4ub(lineColour.r, lineColour.g, lineColour.b, alpha);
            rlVertex3f(at.x, at.y, at.z);
        };
        rlBegin(RL_TRIANGLES);
        corner(stretch.from - fromSide);
        corner(stretch.from + fromSide);
        corner(stretch.to + toSide);
        corner(stretch.from - fromSide);
        corner(stretch.to + toSide);
        corner(stretch.to - toSide);
        rlEnd();
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
