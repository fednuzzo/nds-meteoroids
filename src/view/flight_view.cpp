#include "flight_view.h"

#include "game/alien_target.h"
#include "game/bonus.h"
#include "game/buoy.h"
#include "game/ring_gate.h"
#include "game/score.h"
#include "game/shield_icon.h"
#include "game/target_marker.h"
#include "corridor_view.h"
#include "laser_view.h"
#include "meteoroid_view.h"
#include "planet_view.h"
#include "shield_view.h"
#include "ship_view.h"
#include "star_glow.h"
#include "sun_view.h"
#include "wind_view.h"
#include "world_fall_view.h"
#include "world_view.h"

#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace {

// Interface sizes are for a window 720 high; drawn through UiScale (ADR-9).
// Sizes in the 3D scene are in world units and need no scaling.
// The score, top right like an old arcade (NDS-METEOR-66).
constexpr int scoreFontSize = 36;
constexpr int scoreMargin = 16;

constexpr float centreMarkerLength = 1.0f;
constexpr int sphereCircleSegments = 64;
// The grid on the edge of the exploration sphere: light blue, never solid.
constexpr Color edgeGridColour{115, 190, 255, 255};
constexpr float edgeGridOpacity = 0.7f;
// The defence sphere's grid, when shown: light blue and faint, so as not to
// hide the meteoroids.
constexpr float defenceGridOpacity = 0.16f;

// The stars' size grows with their distance, so that they look the same
// wherever the sky is put: from 0.15 to 0.4 when they were 100 away.
constexpr float smallestDistantStar = 0.0015f; // times the stars' distance
constexpr float largestDistantStar = 0.004f;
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

// The buoys glow: a soft halo in their own colour round their middle, as
// wide as this many times their size, and this bright at its heart.
constexpr float buoyGlowReach = 2.5f;
constexpr float buoyGlowStrength = 0.35f;
constexpr float buoyLineOpacity = 0.95f;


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

// The grid of a sphere, worked out once and again only for another sphere,
// as in another map.
class SphereGrid {
public:
    const std::vector<std::vector<Vec3>>& of(const BoundsSphere& sphere, int meridians,
        int parallels, int segmentsPerLine)
    {
        if (lines_.empty() || !(sphere.centre == sphere_.centre) || sphere.radius != sphere_.radius) {
            sphere_ = sphere;
            lines_ = gridLines(sphere, meridians, parallels, segmentsPerLine);
        }
        return lines_;
    }

private:
    BoundsSphere sphere_;
    std::vector<std::vector<Vec3>> lines_;
};

// The light grid on the edge of the exploration sphere, shown only as the
// ship gets near it, and only round the ship: each short stretch of line as
// visible as the edge warning says at its place.
void drawExplorationEdge(const Flight& flight)
{
    const float warning = flight.edgeWarning();
    if (warning <= 0.0f) {
        return;
    }
    static SphereGrid kept;
    const std::vector<std::vector<Vec3>>& grid = kept.of(flight.exploration(),
        exploration_edge::meridians, exploration_edge::parallels,
        exploration_edge::segmentsPerLine);
    const Vec3 ship = flight.camera().position();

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

// The defence sphere as a fine see-through grid, in the phases of a mission
// that show it.
void drawDefenceGrid(const Flight& flight)
{
    if (!flight.showsDefenceSphere()) {
        return;
    }
    static SphereGrid kept;
    const std::vector<std::vector<Vec3>>& grid = kept.of(flight.bounds(),
        defence_grid::meridians, defence_grid::parallels, defence_grid::segmentsPerLine);
    const Color colour{edgeGridColour.r, edgeGridColour.g, edgeGridColour.b,
        static_cast<unsigned char>(defenceGridOpacity * 255.0f)};
    const std::size_t meridians = static_cast<std::size_t>(defence_grid::meridians);
    for (std::size_t l = 0; l < grid.size(); ++l) {
        const std::vector<Vec3>& line = grid[l];
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            DrawLine3D(toRaylib(line[i]), toRaylib(line[i + 1]), colour);
        }
        if (l >= meridians) {
            DrawLine3D(toRaylib(line.back()), toRaylib(line.front()), colour); // a parallel closes
        }
    }
}

// The buoys of the tutorial: wireframe octahedra in their colour, from
// yellow to green, like part of the ship's interface; they make their own
// light rather than take the sun's.
void drawBuoyFrames(const Buoys& buoys)
{
    for (const Buoy& buoy : buoys.buoys()) {
        const Rgb colour = buoyColour(buoy);
        auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
        const Color line{level(colour.red), level(colour.green), level(colour.blue),
            level(buoyLineOpacity)};
        for (const auto& [from, to] : buoyEdges(buoy)) {
            DrawLine3D(toRaylib(from), toRaylib(to), line);
        }
    }
}

// The rings of the tutorial: thin wireframe doughnuts, yellow until the
// ship has passed through, then green; only those passed and the next one.
void drawRings(const RingCourse& rings)
{
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    for (const RingGate& gate : rings.shown()) {
        const Rgb colour = gate.passed ? buoy::found : buoy::waiting;
        const Color line{level(colour.red), level(colour.green), level(colour.blue),
            level(buoyLineOpacity)};
        for (const auto& [from, to] : ringGateEdges(gate)) {
            DrawLine3D(toRaylib(from), toRaylib(to), line);
        }
    }
}

// Their halo, added to whatever is behind them.
// The aliens of the tutorial: pixel monsters in wireframe, yellow until a
// laser hits them, then green, like the buoys.
void drawAliens(const AlienCourse& aliens)
{
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    for (const AlienTarget& alien : aliens.shown()) {
        const Rgb colour = alien.hit ? buoy::found : buoy::waiting;
        const Color line{level(colour.red), level(colour.green), level(colour.blue),
            level(buoyLineOpacity)};
        for (const auto& [from, to] : alienEdges(alien)) {
            DrawLine3D(toRaylib(from), toRaylib(to), line);
        }
    }
}

// The bonuses: spinning wireframe coins with their symbol, in the colour of
// their kind, a little brighter than the buoys.
void drawBonuses(const Bonuses& bonuses)
{
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    for (const Bonus& item : bonuses.items()) {
        const Rgb colour = bonusColour(item.kind);
        const Color line{level(colour.red), level(colour.green), level(colour.blue), 255};
        for (const auto& [from, to] : bonusEdges(item)) {
            DrawLine3D(toRaylib(from), toRaylib(to), line);
        }
    }
}

// Their halo.
void drawBonusGlows(const Bonuses& bonuses, const Camera3D& camera)
{
    for (const Bonus& item : bonuses.items()) {
        const Rgb colour = bonusColour(item.kind);
        drawStarGlow3D(camera, toRaylib(item.position), buoyGlowReach * bonus::radius,
            StarTint{colour.red, colour.green, colour.blue}, buoyGlowStrength);
    }
}

// Their soft halo, as the buoys have.
void drawAlienGlows(const AlienCourse& aliens, const Camera3D& camera)
{
    for (const AlienTarget& alien : aliens.shown()) {
        const Rgb colour = alien.hit ? buoy::found : buoy::waiting;
        drawStarGlow3D(camera, toRaylib(alien.position), buoyGlowReach * buoy::size,
            StarTint{colour.red, colour.green, colour.blue}, buoyGlowStrength);
    }
}

void drawBuoyGlows(const Buoys& buoys, const Camera3D& camera)
{
    beginStarGlows();
    for (const Buoy& buoy : buoys.buoys()) {
        const Rgb colour = buoyColour(buoy);
        drawStarGlow3D(camera, toRaylib(buoy.position), buoyGlowReach * buoy::size,
            StarTint{colour.red, colour.green, colour.blue}, buoyGlowStrength);
    }
    endStarGlows();
}

// The far-away stars: tiny white balls, bigger and brighter for the bright
// ones, like the stars of the title screen. Their light rises and falls on
// the scene's clock, so the twinkle stops while the scene's time is paused.
void drawDistantStars(const std::vector<DistantStar>& stars, float starRadius, float sceneSeconds,
    const Camera3D& camera)
{
    auto sizeOf = [starRadius](const DistantStar& star) {
        return starRadius
            * (smallestDistantStar + star.brightness * (largestDistantStar - smallestDistantStar));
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

// Whatever is drawn from now on goes in front of what was drawn so far: the
// picture stays, only its depth is forgotten.
void forgetDepth()
{
    rlDrawRenderBatchActive();
    rlColorMask(false, false, false, false);
    rlClearScreenBuffers();
    rlColorMask(true, true, true, true);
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

// The distance to a target, written `gap` pixels beyond `from` along `along`,
// centred on that line.
void drawTargetDistance(float distance, Vector2 from, Vector2 along, const UiScale& scale,
    Color colour)
{
    const std::string text = targetDistanceText(distance);
    const int fontSize = scale.px(target_marker::fontSize);
    const float textWidth = static_cast<float>(MeasureText(text.c_str(), fontSize));
    const float textHeight = static_cast<float>(fontSize);
    const float reach = static_cast<float>(scale.px(target_marker::textGap))
        + 0.5f * (std::abs(along.x) * textWidth + std::abs(along.y) * textHeight);
    const Vector2 at{from.x + along.x * reach, from.y + along.y * reach};
    DrawText(text.c_str(), static_cast<int>(at.x - textWidth / 2.0f),
        static_cast<int>(at.y - textHeight / 2.0f), fontSize, colour);
}

// A filled triangle with a thin dark edge, whichever way round it turns.
void drawOutlinedTriangle(Vector2 a, Vector2 b, Vector2 c, Color fill, const UiScale& scale)
{
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    DrawTriangle(a, b, c, fill);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    const float thickness = std::max(1.0f, scale.factor());
    const Color edge = Fade(BLACK, target_marker::opacity);
    DrawLineEx(a, b, thickness, edge);
    DrawLineEx(b, c, thickness, edge);
    DrawLineEx(c, a, thickness, edge);
}

// A target to point the player to, and the colour of its marker: light
// blue for the defence sphere's centre, yellow for the buoys not found yet.
struct ShownTarget {
    TargetMarker marker;
    Color colour;
};

// A target (src/game/target_marker): in view, a diamond right on it; out of
// view, an arrow circling the reticle's `middle`, pointing the way to turn.
// Either way its distance is written beside it, in its colour.
void drawTargetMarker(const TargetMarker& target, Color tint, Vector2 middle, const UiScale& scale)
{
    namespace look = target_marker;
    const Color colour{tint.r, tint.g, tint.b, static_cast<unsigned char>(255.0f * look::opacity)};

    if (target.inView) {
        const Vector2 at{target.across * static_cast<float>(GetScreenWidth()),
            target.down * static_cast<float>(GetScreenHeight())};
        const auto size = static_cast<float>(scale.px(look::markerSize));
        const auto corners = targetMarkerCorners();
        auto corner = [&](std::size_t i) {
            return Vector2{at.x + corners[i].right * size, at.y + corners[i].down * size};
        };
        // The diamond's outline only, so the target itself shows through.
        const float thickness = std::max(2.0f, 2.0f * scale.factor());
        for (std::size_t i = 0; i < corners.size(); ++i) {
            DrawLineEx(corner(i), corner((i + 1) % corners.size()), thickness, colour);
        }
        drawTargetDistance(target.distance, {at.x, at.y + 0.5f * size}, {0.0f, 1.0f}, scale, colour);
        return;
    }

    const auto ring = static_cast<float>(scale.px(look::ringRadius));
    const auto length = static_cast<float>(scale.px(look::arrowLength));
    const auto halfWidth = static_cast<float>(scale.px(look::arrowWidth)) / 2.0f;
    const Vector2 along{target.arrow.right, target.arrow.down};
    const Vector2 across{-along.y, along.x};
    const Vector2 base{middle.x + along.x * ring, middle.y + along.y * ring};
    const Vector2 tip{base.x + along.x * length, base.y + along.y * length};
    const Vector2 left{base.x + across.x * halfWidth, base.y + across.y * halfWidth};
    const Vector2 right{base.x - across.x * halfWidth, base.y - across.y * halfWidth};
    drawOutlinedTriangle(tip, left, right, colour, scale);
    drawTargetDistance(target.distance, tip, along, scale, colour);
}

// The reticle where the guns are aiming, unless that point is behind the eye,
// with the shield's icon beside it, the warning when the shield cannot
// charge, and the markers of the targets there are, if any.
void drawReticle(const Camera3D& camera, const ViewPoint& view, Vec3 aim, const Shield& shield,
    bool insideDefence, const std::vector<ShownTarget>& targets, float glare, const UiScale& scale)
{
    if (dot(aim - view.eye, view.forward) <= 0.0f) {
        return;
    }
    const Vector2 middle = GetWorldToScreen(toRaylib(aim), camera);
    const auto radius = static_cast<float>(scale.px(reticleRadius));
    const auto tick = static_cast<float>(scale.px(reticleTickLength));
    const float thickness = std::max(1.0f, reticleThickness * scale.factor());
    const Color colour = Fade(WHITE, reticleOpacity);

    // In the sun's glare a white reticle would be lost: a dark one, a little
    // wider, shows under it as the glare grows.
    const Color under = Fade(BLACK, 0.75f * std::min(1.0f, 2.0f * glare));
    const float wider = thickness + std::max(1.0f, scale.factor());
    DrawRing(middle, radius - wider, radius + wider, 0.0f, 360.0f, 48, under);
    DrawRing(middle, radius - thickness / 2.0f, radius + thickness / 2.0f, 0.0f, 360.0f, 48, colour);
    const Vector2 ways[] = {{1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}};
    for (const Vector2& way : ways) {
        const Vector2 outer{middle.x + way.x * radius, middle.y + way.y * radius};
        const Vector2 inner{middle.x + way.x * (radius - tick), middle.y + way.y * (radius - tick)};
        DrawLineEx(outer, inner, 3.0f * thickness, under);
        DrawLineEx(outer, inner, thickness, colour);
    }
    drawShieldIcon(shield, middle, radius, scale);
    if (showShieldWarning(insideDefence)) {
        drawShieldWarning(middle, radius, scale);
    }
    for (const ShownTarget& target : targets) {
        drawTargetMarker(target.marker, target.colour, middle, scale);
    }
}

} // namespace

ScreenPoint reticleOnScreen(const Flight& flight)
{
    const Vector2 at = GetWorldToScreen(toRaylib(flight.aimPoint()), toRaylibCamera(flight.viewPoint()));
    return {at.x, at.y};
}

void drawFlight(const Flight& flight, const DebugToggles& shown, const UiScale& scale)
{
    ClearBackground(BLACK);

    // Each thing is drawn only while it is to be shown.
    const DebugToggles& toggles = shown;

    const ViewPoint view = flight.viewPoint();
    const Camera3D camera = toRaylibCamera(view);
    // How far the ship is from the defence sphere's centre: the arrow and
    // the boldness of the sphere's circles follow it.
    const float shipDistance = length(flight.shipPose().position - flight.bounds().centre);
    // First the backdrop, out to the farthest stars...
    rlSetClipPlanes(Flight::nearestBackdrop, flight.map().farthestDrawn);
    BeginMode3D(camera);
    if (toggles.distantStars) {
        drawDistantStars(flight.distantStars(), flight.map().distantStarRadius,
            flight.elapsedSeconds(), camera);
    }
    if (toggles.sun) {
        drawSun(flight.light(), flight.map().sunRadius, flight.elapsedSeconds(), camera);
    }
    if (toggles.planets) {
        const std::vector<PlanetPose> poses = flight.planetPoses();
        drawPlanets(flight.planets(), poses, flight.light());
        drawPlanetParticles(flight.planets(), poses, flight.planetParticles(),
            flight.light(), camera);
    }
    // Not an option: the world to defend, if the map has one. It hides the
    // sky behind its horizon.
    drawWorld(flight.craters());
    EndMode3D();

    // ...then, in front of it all, what is near the ship.
    forgetDepth();
    rlSetClipPlanes(Flight::nearestDrawn, flight.map().farthestDrawn);
    BeginMode3D(camera);
    drawMeteoroids(flight.meteoroids(), flight.light());
    if (toggles.buoys) {
        drawBuoyFrames(flight.buoys());
        drawRings(flight.rings());
        drawAliens(flight.aliens());
    }
    // Not an option: a bonus is part of the game.
    drawBonuses(flight.bonuses());
    const bool shipThere = flight.shipLife().alive();
    if (toggles.ship && shipThere) {
        drawShip(flight.ship(), flight.shipPose(), flight.light(), view.eye);
    }
    if (toggles.centreMarker) {
        drawCentreMarker();
    }
    // A map with a corridor has no defence sphere to show.
    const std::optional<DefenceCorridor>& corridor = flight.map().corridor;
    if (toggles.boundsSphere && !corridor) {
        drawBoundsSphere(flight.bounds(), shipDistance,
            defenceSphereEmphasis(shipDistance, flight.bounds().radius,
                flight.exploration().radius));
    }
    // Not an option: it warns the player of the edge.
    drawExplorationEdge(flight);
    drawDefenceGrid(flight);
    // Nor is this one: the corridor shows where the meteoroids will pass.
    if (corridor) {
        drawCorridor(*corridor, flight.corridorStrength(), flight.elapsedSeconds(), view.eye);
    }
    if (toggles.wind) {
        drawWind(flight.windStreaks(), view.eye);
    }
    // Last, since their light adds to everything behind them.
    drawMeteoroidStrikes(flight.meteoroids(), flight.meteoroidField().bursts(), camera);
    drawWorldFalls(flight.meteoroids(), flight.impacts(), camera);
    drawLasers(flight.lasers(), flight.ship(), flight.shipPose(), camera);
    if (shipThere) {
        drawShield(flight.shield(), flight.shipPose().position, view.eye);
    }
    drawWreckFlash(flight.shipLife(), camera);
    if (toggles.buoys) {
        drawBuoyGlows(flight.buoys(), camera);
        drawAlienGlows(flight.aliens(), camera);
    }
    drawBonusGlows(flight.bonuses(), camera);
    EndMode3D();
    rlSetClipPlanes(RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR);
    if (toggles.sun) {
        drawSunGlare(flight.light(), flight.sunGlare(), camera);
    }

    if (toggles.aim && shipThere) {
        const float aspect = static_cast<float>(GetScreenWidth())
            / static_cast<float>(GetScreenHeight());
        auto markerFor = [&](Vec3 at) {
            return targetMarker(view, at, ship_view::verticalFieldOfViewDegrees, aspect);
        };
        std::vector<ShownTarget> targets;
        // Out of the defence sphere, its centre is the target to find.
        if (!flight.shipInsideDefence()) {
            targets.push_back({markerFor(flight.bounds().centre), edgeGridColour});
        }
        // Every bonus waiting, in the colour of its kind.
        for (const Bonus& item : flight.bonuses().items()) {
            auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
            const Rgb colour = bonusColour(item.kind);
            targets.push_back({markerFor(item.position),
                Color{level(colour.red), level(colour.green), level(colour.blue), 255}});
        }
        // So is every buoy not found yet, in yellow.
        if (toggles.buoys) {
            auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
            const Color yellow{level(buoy::waiting.red), level(buoy::waiting.green),
                level(buoy::waiting.blue), 255};
            for (const Vec3& waiting : flight.buoys().waitingPositions()) {
                targets.push_back({markerFor(waiting), yellow});
            }
            // And the ring whose turn it is.
            if (const auto next = flight.rings().next()) {
                targets.push_back({markerFor(next->centre), yellow});
            }
            // And the alien whose turn it is.
            if (const auto next = flight.aliens().next()) {
                targets.push_back({markerFor(next->position), yellow});
            }
            // And every piece of the tutorial's slow meteoroid still whole.
            for (const Vec3& slow : flight.slowMeteoroids()) {
                targets.push_back({markerFor(slow), yellow});
            }
        }
        drawReticle(camera, view, flight.aimPoint(), flight.shield(),
            flight.shipInsideDefence(), targets, toggles.sun ? flight.sunGlare() : 0.0f, scale);
    }

    // The score is always there, whatever the options say.
    const std::string score = scoreText(flight.score().value());
    const int scoreSize = scale.px(scoreFontSize);
    const int scoreX = GetScreenWidth() - scale.px(scoreMargin) - MeasureText(score.c_str(), scoreSize);
    DrawText(score.c_str(), scoreX, scale.px(scoreMargin), scoreSize, WHITE);
}
