#include "debug_scene_view.h"

#include "game/debug_panel.h"
#include "menu_view.h"

#include "raylib.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

constexpr int labelFontSize = 24;
constexpr int labelTop = 16;

constexpr float fieldOfViewDegrees = 60.0f;
constexpr float centreMarkerLength = 1.0f;
constexpr int sphereCircleSegments = 64;

constexpr float smallestDistantStar = 0.15f;
constexpr float largestDistantStar = 0.4f;

constexpr int pauseHeadingFontSize = 72;
constexpr int gapBelowPauseHeading = 24;

constexpr int panelLeft = 10;
constexpr int panelTop = 10;
constexpr int panelPadding = 10;
constexpr int panelFontSize = 18;
constexpr int panelLineHeight = 22;

Vector3 toRaylib(Vec3 v)
{
    return {v.x, v.y, v.z};
}

Camera3D toRaylibCamera(const FreeCamera& freeCamera)
{
    Camera3D camera{};
    camera.position = toRaylib(freeCamera.position());
    camera.target = toRaylib(freeCamera.position() + freeCamera.forward());
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = fieldOfViewDegrees;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

// Three short coloured segments at the centre of the scene, one along each
// axis: X red, Y green, Z blue.
void drawCentreMarker()
{
    const Vector3 centre = {0.0f, 0.0f, 0.0f};
    DrawLine3D(centre, {centreMarkerLength, 0.0f, 0.0f}, RED);
    DrawLine3D(centre, {0.0f, centreMarkerLength, 0.0f}, GREEN);
    DrawLine3D(centre, {0.0f, 0.0f, centreMarkerLength}, BLUE);
}

void drawCircle(const BoundsSphere& sphere, Axis axis, Color colour)
{
    const std::vector<Vec3> points = circlePoints(sphere, axis, sphereCircleSegments);
    for (std::size_t i = 0; i < points.size(); ++i) {
        const Vec3 next = points[(i + 1) % points.size()];
        DrawLine3D(toRaylib(points[i]), toRaylib(next), colour);
    }
}

// The boundary sphere as three wireframe circles, one round each axis,
// coloured like the centre marker: round X red, round Y green, round Z blue.
void drawBoundsSphere(const BoundsSphere& sphere)
{
    drawCircle(sphere, Axis::X, RED);
    drawCircle(sphere, Axis::Y, GREEN);
    drawCircle(sphere, Axis::Z, BLUE);
}

// The far-away stars: tiny white balls, bigger and brighter for the bright
// ones, like the stars of the title screen.
void drawDistantStars(const std::vector<DistantStar>& stars)
{
    for (const DistantStar& star : stars) {
        const float size = smallestDistantStar
            + star.brightness * (largestDistantStar - smallestDistantStar);
        const auto level = static_cast<unsigned char>(255.0f * star.brightness);
        const Color colour = {level, level, level, 255};
        DrawSphereEx(toRaylib(star.position), size, 4, 4, colour);
    }
}

// The info panel in the top-left corner: a dark, see-through box with the
// lines of text composed by the game logic.
void drawInfoPanel(const DebugScene& debugScene)
{
    const std::vector<std::string> lines =
        debugPanelLines(debugPanelData(debugScene, GetFPS()));

    int widest = 0;
    for (const std::string& line : lines) {
        widest = std::max(widest, MeasureText(line.c_str(), panelFontSize));
    }
    const int lineCount = static_cast<int>(lines.size());
    const int width = widest + 2 * panelPadding;
    const int height = lineCount * panelLineHeight + 2 * panelPadding;
    DrawRectangle(panelLeft, panelTop, width, height, Fade(BLACK, 0.6f));

    for (int i = 0; i < lineCount; ++i) {
        const std::string& line = lines[static_cast<std::size_t>(i)];
        DrawText(line.c_str(), panelLeft + panelPadding,
            panelTop + panelPadding + i * panelLineHeight, panelFontSize, WHITE);
    }
}

// A menu over the scene ("PAUSA", "OPZIONI"): the heading big and yellow,
// the menu under it, both in the middle of the screen.
void drawMenuWithHeading(const char* heading, const Menu& menu)
{
    const int centreX = GetScreenWidth() / 2;
    const int headingY = GetScreenHeight() / 2 - pauseHeadingFontSize - gapBelowPauseHeading;
    const int headingWidth = MeasureText(heading, pauseHeadingFontSize);
    DrawText(heading, centreX - headingWidth / 2, headingY, pauseHeadingFontSize, YELLOW);

    drawMenu(menu, centreX, GetScreenHeight() / 2);
}

} // namespace

void drawDebugScene(const DebugScene& debugScene)
{
    ClearBackground(BLACK);

    // Each thing is drawn only while its option is on.
    const DebugToggles& toggles = debugScene.toggles();

    BeginMode3D(toRaylibCamera(debugScene.camera()));
    if (toggles.distantStars) {
        drawDistantStars(debugScene.distantStars());
    }
    if (toggles.centreMarker) {
        drawCentreMarker();
    }
    if (toggles.boundsSphere) {
        drawBoundsSphere(debugScene.bounds());
    }
    EndMode3D();

    const int labelX =
        (GetScreenWidth() - MeasureText(DebugScene::labelText, labelFontSize)) / 2;
    DrawText(DebugScene::labelText, labelX, labelTop, labelFontSize, YELLOW);

    if (toggles.infoPanel) {
        drawInfoPanel(debugScene);
    }

    if (debugScene.isOptionsMenuOpen()) {
        drawMenuWithHeading(OptionsMenu::headingText, debugScene.optionsMenu().menu());
    } else if (debugScene.pauseMenu().isOpen()) {
        drawMenuWithHeading(PauseMenu::headingText, debugScene.pauseMenu().menu());
    }
}
