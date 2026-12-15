#include "debug_scene_view.h"

#include "raylib.h"

#include <vector>

namespace {

constexpr int labelFontSize = 24;
constexpr int labelTop = 16;

constexpr float fieldOfViewDegrees = 60.0f;
constexpr float centreMarkerLength = 1.0f;
constexpr int sphereCircleSegments = 64;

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

} // namespace

void drawDebugScene(const DebugScene& debugScene)
{
    ClearBackground(BLACK);

    BeginMode3D(toRaylibCamera(debugScene.camera()));
    drawCentreMarker();
    drawBoundsSphere(debugScene.bounds());
    EndMode3D();

    const int labelX =
        (GetScreenWidth() - MeasureText(DebugScene::labelText, labelFontSize)) / 2;
    DrawText(DebugScene::labelText, labelX, labelTop, labelFontSize, YELLOW);
}
