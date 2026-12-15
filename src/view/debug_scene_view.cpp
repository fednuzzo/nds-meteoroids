#include "debug_scene_view.h"

#include "raylib.h"

namespace {

constexpr int labelFontSize = 24;
constexpr int labelTop = 16;

} // namespace

void drawDebugScene(const DebugScene& debugScene)
{
    static_cast<void>(debugScene); // nothing in the scene to draw yet

    ClearBackground(BLACK);

    const int labelX =
        (GetScreenWidth() - MeasureText(DebugScene::labelText, labelFontSize)) / 2;
    DrawText(DebugScene::labelText, labelX, labelTop, labelFontSize, YELLOW);
}
