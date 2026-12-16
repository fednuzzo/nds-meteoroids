#include "debug_scene_view.h"

#include "game/debug_panel.h"
#include "game/home_arrow.h"
#include "game/shield_icon.h"
#include "game/ui_scale.h"
#include "laser_view.h"
#include "meteoroid_view.h"
#include "menu_view.h"
#include "planet_view.h"
#include "shield_view.h"
#include "ship_view.h"
#include "star_glow.h"
#include "sun_view.h"

#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

// Interface sizes are for a window 720 high; drawn through UiScale (ADR-9).
// Sizes in the 3D scene are in world units and need no scaling.
constexpr int labelFontSize = 24;
constexpr int labelTop = 16;

constexpr float centreMarkerLength = 1.0f;
constexpr int sphereCircleSegments = 64;
// The grid on the edge of the exploration sphere: light blue, never solid.
constexpr Color edgeGridColour{115, 190, 255, 255};
constexpr float edgeGridOpacity = 0.7f;

// The stars' size grows with their distance, so that they look the same
// wherever the sky is put: from 0.15 to 0.4 when they were 100 away.
constexpr float smallestDistantStar = 0.0015f * DebugScene::distantStarRadius;
constexpr float largestDistantStar = 0.004f * DebugScene::distantStarRadius;
// The halo round each distant star: how wide it is, as many times the
// star's own size, and how bright it is at its heart compared with the star.
constexpr float distantGlowReach = 6.0f;
constexpr float distantGlowStrength = 0.8f;

// The reticle, for a window 720 high: a thin circle and four ticks pointing
// in towards its middle, see-through white.
// The flash of the ship's end, in the scene's units.
constexpr float wreckGlowSize = 9.0f;
constexpr float wreckHeartSize = 3.0f;
constexpr StarTint wreckGlowTint{1.0f, 0.55f, 0.2f}; // orange

constexpr int reticleRadius = 14;
constexpr int reticleTickLength = 6;
constexpr float reticleThickness = 1.5f;
constexpr float reticleOpacity = 0.7f;

constexpr int panelLeft = 10;
constexpr int panelTop = 10;
constexpr int panelPadding = 10;
constexpr int panelFontSize = 18;
constexpr int panelLineHeight = 22;

Vector3 toRaylib(Vec3 v)
{
    return {v.x, v.y, v.z};
}

// The view from just above and behind the ship (src/game/ship_view_point).
Camera3D toRaylibCamera(const ViewPoint& view)
{
    Camera3D camera{};
    camera.position = toRaylib(view.eye);
    camera.target = toRaylib(view.eye + view.forward);
    camera.up = toRaylib(view.up);
    camera.fovy = ship_view::verticalFieldOfViewDegrees;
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

// The defence sphere as three wireframe circles, one round each axis,
// coloured like the centre marker: round X red, round Y green, round Z blue.
// Seen from out of it each circle is drawn as several rings side by side,
// about a pixel apart, so it stands out more the farther the ship is.
void drawBoundsSphere(const BoundsSphere& sphere, float distanceFromCentre, float emphasis)
{
    const int extra = extraRingsFor(emphasis);
    const float spacing = defence_sphere_look::ringSpacingPerDistance * distanceFromCentre;
    for (int ring = -extra; ring <= extra; ++ring) {
        BoundsSphere shifted = sphere;
        shifted.radius = sphere.radius + static_cast<float>(ring) * spacing;
        drawCircle(shifted, Axis::X, RED);
        drawCircle(shifted, Axis::Y, GREEN);
        drawCircle(shifted, Axis::Z, BLUE);
    }
}

// The light grid on the edge of the exploration sphere, shown only as the
// ship gets near it, and only round the ship: each short stretch of line as
// visible as the edge warning says at its place.
void drawExplorationEdge(const DebugScene& debugScene)
{
    const float warning = debugScene.edgeWarning();
    if (warning <= 0.0f) {
        return;
    }
    // The sphere never changes: its grid is worked out once.
    static const std::vector<std::vector<Vec3>> grid = gridLines(debugScene.exploration(),
        exploration_edge::meridians, exploration_edge::parallels,
        exploration_edge::segmentsPerLine);
    const Vec3 ship = debugScene.camera().position();

    auto drawStretch = [&](Vec3 from, Vec3 to) {
        const float opacity = gridOpacityAt((from + to) * 0.5f, ship, warning) * edgeGridOpacity;
        if (opacity > 0.0f) {
            const Color colour{edgeGridColour.r, edgeGridColour.g, edgeGridColour.b,
                static_cast<unsigned char>(opacity * 255.0f)};
            DrawLine3D(toRaylib(from), toRaylib(to), colour);
        }
    };

    const std::size_t meridians = static_cast<std::size_t>(exploration_edge::meridians);
    for (std::size_t l = 0; l < grid.size(); ++l) {
        const std::vector<Vec3>& line = grid[l];
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            drawStretch(line[i], line[i + 1]);
        }
        if (l >= meridians) {
            drawStretch(line.back(), line.front()); // a parallel closes on itself
        }
    }
}

// The far-away stars: tiny white balls, bigger and brighter for the bright
// ones, like the stars of the title screen. Their light rises and falls on
// the scene's clock, so the twinkle stops while the scene's time is paused.
void drawDistantStars(const std::vector<DistantStar>& stars, float sceneSeconds,
    const Camera3D& camera)
{
    auto sizeOf = [](const DistantStar& star) {
        return smallestDistantStar + star.brightness * (largestDistantStar - smallestDistantStar);
    };
    auto lightOf = [sceneSeconds](const DistantStar& star) {
        return star.brightness * twinkleLight(star.twinkle, sceneSeconds);
    };

    for (const DistantStar& star : stars) {
        // The light dims the colour itself: a solid sphere, darker when faint.
        const float light = lightOf(star);
        const StarTint dimmed{star.tint.red * light, star.tint.green * light, star.tint.blue * light};
        DrawSphereEx(toRaylib(star.position), sizeOf(star), 4, 4, starColour(dimmed, 1.0f));
    }

    // Then the halos, which soften each star and make it radiant.
    beginStarGlows();
    for (const DistantStar& star : stars) {
        drawStarGlow3D(camera, toRaylib(star.position), distantGlowReach * sizeOf(star),
            star.tint, distantGlowStrength * lightOf(star));
    }
    endStarGlows();
}

// The flash where the ship was destroyed: a white heart in a large orange
// glow, its light added to the scene, gone in ship_life::flashSeconds.
void drawWreckFlash(const ShipLife& life, const Camera3D& camera)
{
    const float strength = wreckFlashStrength(life.secondsSinceDestroyed());
    if (life.alive() || strength <= 0.0f) {
        return;
    }
    const Vec3 at = life.wreckAt();
    beginStarGlows();
    drawStarGlow3D(camera, toRaylib(at), wreckGlowSize, wreckGlowTint, strength);
    drawStarGlow3D(camera, toRaylib(at), wreckHeartSize, whiteStar, strength);
    endStarGlows();
}

// The shield's icon just right of the reticle's ring, its middle level
// with the reticle's (src/game/shield_icon).
void drawShieldIcon(const Shield& shield, Vector2 reticle, float ringRadius, const UiScale& scale)
{
    using namespace shield_icon;
    const auto width = static_cast<float>(scale.px(shield_icon::width));
    const auto height = static_cast<float>(scale.px(shield_icon::height));
    const float left = reticle.x + ringRadius + static_cast<float>(scale.px(gap));
    const float top = reticle.y - height / 2.0f;
    auto onScreen = [&](IconPoint point) {
        return Vector2{left + point.across * width, top + point.down * height};
    };

    const Rgb colour = shieldIconColour(shield);
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    const Color fill{level(colour.red), level(colour.green), level(colour.blue), level(opacity)};
    const Color edge = Fade(BLACK, opacity);

    // Filled as a fan from its middle; drawn whichever way round it turns.
    const std::vector<IconPoint> outline = shieldIconOutline();
    const Vector2 middle = onScreen({0.5f, 0.45f});
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    for (std::size_t i = 0; i < outline.size(); ++i) {
        DrawTriangle(middle, onScreen(outline[i]), onScreen(outline[(i + 1) % outline.size()]), fill);
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    const float thickness = std::max(1.0f, scale.factor());
    for (std::size_t i = 0; i < outline.size(); ++i) {
        DrawLineEx(onScreen(outline[i]), onScreen(outline[(i + 1) % outline.size()]), thickness, edge);
    }
}

// The warning beside the shield's icon while the ship is out of the defence
// sphere: a yellow triangle with a black exclamation mark.
void drawShieldWarning(Vector2 reticle, float ringRadius, const UiScale& scale)
{
    namespace look = shield_warning;
    const float left = reticle.x + ringRadius + static_cast<float>(scale.px(shield_icon::gap))
        + static_cast<float>(scale.px(shield_icon::width)) + static_cast<float>(scale.px(look::gap));
    const auto width = static_cast<float>(scale.px(look::width));
    const auto height = static_cast<float>(scale.px(look::height));
    const float top = reticle.y - height / 2.0f;
    auto onScreen = [&](IconPoint point) {
        return Vector2{left + point.across * width, top + point.down * height};
    };
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    const Color yellow{level(look::colour.red), level(look::colour.green), level(look::colour.blue),
        level(shield_icon::opacity)};
    const Color black = Fade(BLACK, shield_icon::opacity);

    const std::vector<IconPoint> corners = shieldWarningTriangle();
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    DrawTriangle(onScreen(corners[0]), onScreen(corners[1]), onScreen(corners[2]), yellow);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    const float thickness = std::max(1.0f, scale.factor());
    for (std::size_t i = 0; i < corners.size(); ++i) {
        DrawLineEx(onScreen(corners[i]), onScreen(corners[(i + 1) % corners.size()]), thickness, black);
    }
    // The exclamation mark: a short bar and a dot below it.
    const float markWidth = std::max(1.0f, look::markThickness * width);
    DrawLineEx(onScreen({0.5f, look::markTop}), onScreen({0.5f, look::markBottom}), markWidth, black);
    DrawCircleV(onScreen({0.5f, look::dotAt}), markWidth * 0.6f, black);
}

// Round the reticle's middle, the arrow towards the defence sphere's
// centre and, beyond its tip, how far it is.
void drawHomeArrow(Vector2 middle, ScreenDirection way, float distance, const UiScale& scale)
{
    namespace look = home_arrow;
    const auto ring = static_cast<float>(scale.px(look::ringRadius));
    const auto length = static_cast<float>(scale.px(look::length));
    const auto halfWidth = static_cast<float>(scale.px(look::width)) / 2.0f;
    const Vector2 along{way.right, way.down};
    const Vector2 across{-way.down, way.right};
    const Vector2 base{middle.x + along.x * ring, middle.y + along.y * ring};
    const Vector2 tip{base.x + along.x * length, base.y + along.y * length};
    const Vector2 left{base.x + across.x * halfWidth, base.y + across.y * halfWidth};
    const Vector2 right{base.x - across.x * halfWidth, base.y - across.y * halfWidth};
    const Color colour{edgeGridColour.r, edgeGridColour.g, edgeGridColour.b,
        static_cast<unsigned char>(255.0f * look::opacity)};

    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    DrawTriangle(tip, left, right, colour);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    const float thickness = std::max(1.0f, scale.factor());
    const Color edge = Fade(BLACK, look::opacity);
    DrawLineEx(tip, left, thickness, edge);
    DrawLineEx(left, right, thickness, edge);
    DrawLineEx(right, tip, thickness, edge);

    // The distance just beyond the tip, centred on the arrow's line.
    const std::string text = homeDistanceText(distance);
    const int fontSize = scale.px(look::fontSize);
    const float textWidth = static_cast<float>(MeasureText(text.c_str(), fontSize));
    const float textHeight = static_cast<float>(fontSize);
    const float reach = static_cast<float>(scale.px(look::textGap))
        + 0.5f * (std::abs(along.x) * textWidth + std::abs(along.y) * textHeight);
    const Vector2 at{tip.x + along.x * reach, tip.y + along.y * reach};
    DrawText(text.c_str(), static_cast<int>(at.x - textWidth / 2.0f),
        static_cast<int>(at.y - textHeight / 2.0f), fontSize, colour);
}

// The reticle where the guns are aiming, unless that point is behind the eye,
// with the shield's icon beside it, the warning when the shield cannot
// charge, and, out of the defence sphere, the arrow back to its centre.
void drawReticle(const Camera3D& camera, const ViewPoint& view, Vec3 aim, const Shield& shield,
    bool insideDefence, Vec3 home, float homeDistance, const UiScale& scale)
{
    if (dot(aim - view.eye, view.forward) <= 0.0f) {
        return;
    }
    const Vector2 middle = GetWorldToScreen(toRaylib(aim), camera);
    const auto radius = static_cast<float>(scale.px(reticleRadius));
    const auto tick = static_cast<float>(scale.px(reticleTickLength));
    const float thickness = std::max(1.0f, reticleThickness * scale.factor());
    const Color colour = Fade(WHITE, reticleOpacity);

    DrawRing(middle, radius - thickness / 2.0f, radius + thickness / 2.0f, 0.0f, 360.0f, 48, colour);
    const Vector2 ways[] = {{1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}};
    for (const Vector2& way : ways) {
        const Vector2 outer{middle.x + way.x * radius, middle.y + way.y * radius};
        const Vector2 inner{middle.x + way.x * (radius - tick), middle.y + way.y * (radius - tick)};
        DrawLineEx(outer, inner, thickness, colour);
    }
    drawShieldIcon(shield, middle, radius, scale);
    if (showShieldWarning(insideDefence)) {
        drawShieldWarning(middle, radius, scale);
    }
    if (!insideDefence) {
        drawHomeArrow(middle, homeArrowDirection(view, home), homeDistance, scale);
    }
}

// The info panel in the top-left corner: a dark, see-through box with the
// lines of text composed by the game logic.
void drawInfoPanel(const DebugScene& debugScene, const UiScale& scale)
{
    const std::vector<std::string> lines =
        debugPanelLines(debugPanelData(debugScene, GetFPS()));

    const int fontSize = scale.px(panelFontSize);
    const int lineHeight = scale.px(panelLineHeight);
    const int padding = scale.px(panelPadding);
    const int left = scale.px(panelLeft);
    const int top = scale.px(panelTop);

    int widest = 0;
    for (const std::string& line : lines) {
        widest = std::max(widest, MeasureText(line.c_str(), fontSize));
    }
    const int lineCount = static_cast<int>(lines.size());
    const int width = widest + 2 * padding;
    const int height = lineCount * lineHeight + 2 * padding;
    DrawRectangle(left, top, width, height, Fade(BLACK, 0.6f));

    for (int i = 0; i < lineCount; ++i) {
        const std::string& line = lines[static_cast<std::size_t>(i)];
        DrawText(line.c_str(), left + padding, top + padding + i * lineHeight,
            fontSize, WHITE);
    }
}

} // namespace

void drawDebugScene(const DebugScene& debugScene, bool showPauseMenu)
{
    const UiScale scale(GetScreenHeight());

    ClearBackground(BLACK);

    // Each thing is drawn only while its option is on.
    const DebugToggles& toggles = debugScene.toggles();

    const ViewPoint view = debugScene.viewPoint();
    const Camera3D camera = toRaylibCamera(view);
    // How far the ship is from the defence sphere's centre: the arrow and
    // the boldness of the sphere's circles follow it.
    const float shipDistance = length(debugScene.shipPose().position - debugScene.bounds().centre);
    // The sky is far away: the scene is drawn out to the farthest stars,
    // and from a little nearer than raylib would, for more depth precision.
    rlSetClipPlanes(DebugScene::nearestDrawn, DebugScene::farthestDrawn);
    BeginMode3D(camera);
    if (toggles.distantStars) {
        drawDistantStars(debugScene.distantStars(), debugScene.clock().elapsedSeconds(), camera);
    }
    if (toggles.sun) {
        drawSun(debugScene.light(), DebugScene::sunRadius, camera);
    }
    if (toggles.planets) {
        const std::vector<PlanetPose> poses = debugScene.planetPoses();
        drawPlanets(debugScene.planets(), poses, debugScene.light());
        drawPlanetParticles(debugScene.planets(), poses, debugScene.planetParticles(),
            debugScene.light(), camera);
    }
    drawMeteoroids(debugScene.meteoroids(), debugScene.light());
    const bool shipThere = debugScene.shipLife().alive();
    if (toggles.ship && shipThere) {
        drawShip(debugScene.ship(), debugScene.shipPose(), debugScene.light(), view.eye);
    }
    if (toggles.centreMarker) {
        drawCentreMarker();
    }
    if (toggles.boundsSphere) {
        drawBoundsSphere(debugScene.bounds(), shipDistance,
            defenceSphereEmphasis(shipDistance, debugScene.bounds().radius,
                debugScene.exploration().radius));
    }
    // Not an option: it warns the player of the edge.
    drawExplorationEdge(debugScene);
    // Last, since their light adds to everything behind them.
    drawLasers(debugScene.lasers(), debugScene.ship(), debugScene.shipPose(), camera);
    if (shipThere) {
        drawShield(debugScene.shield(), debugScene.shipPose().position);
    }
    drawWreckFlash(debugScene.shipLife(), camera);
    EndMode3D();
    rlSetClipPlanes(RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR);

    if (toggles.aim && shipThere) {
        drawReticle(camera, view, debugScene.aimPoint(), debugScene.shield(),
            debugScene.shipInsideDefence(), debugScene.bounds().centre, shipDistance, scale);
    }

    const int labelSize = scale.px(labelFontSize);
    const int labelX = (GetScreenWidth() - MeasureText(DebugScene::labelText, labelSize)) / 2;
    DrawText(DebugScene::labelText, labelX, scale.px(labelTop), labelSize, YELLOW);

    if (toggles.infoPanel) {
        drawInfoPanel(debugScene, scale);
    }

    if (showPauseMenu && debugScene.pauseMenu().isOpen()) {
        drawMenuWithHeading(PauseMenu::headingText, debugScene.pauseMenu().menu(), scale);
    }
}
