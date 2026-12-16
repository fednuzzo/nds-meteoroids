#pragma once

#include "vec3.h"

#include <vector>

// A sphere round the centre of the scene. Two of them, with the same centre:
// the defence sphere (radius 50), which the meteoroids cross and the player
// defends, and the much larger exploration sphere (radius 200), where the
// ship can fly anywhere inside and up to its edge, but never out of it.
// Plain C++: no raylib here, so it can be tested without a window.
struct BoundsSphere {
    // How far inside the edge the player stops, so the circles drawn on the
    // edge are never cut by the camera.
    static constexpr float edgeMargin = 0.5f;

    Vec3 centre{};
    float radius = 50.0f;
};

// The edge of the exploration sphere warns the player before the ship gets
// there: a light grid appears on it round the ship, sharper and sharper.
namespace exploration_edge {
// How far from the edge the grid starts to show.
constexpr float warningDistance = 40.0f;
// The grid: meridians all round, and parallels from pole to pole.
constexpr int meridians = 72;  // one every 5 degrees
constexpr int parallels = 35;  // one every 5 degrees, poles left out
constexpr int segmentsPerLine = 144;
// Round the ship the grid is at full strength out to `clearReach`, then
// fades out by `fadedReach`: only the stretch of edge ahead of the ship shows.
constexpr float clearReach = 30.0f;
constexpr float fadedReach = 90.0f;
} // namespace exploration_edge

// The defence sphere shown as a fine see-through grid, in the phases of a
// mission that show it (NDS-METEOR-91): meridians and parallels every 5
// degrees, like the exploration edge.
namespace defence_grid {
constexpr int meridians = 72;
constexpr int parallels = 35;
constexpr int segmentsPerLine = 72;
} // namespace defence_grid

// Seen from out of the defence sphere, its circles are drawn as several
// rings side by side, so it is easy to spot even from the edge of the
// exploration sphere (NDS-METEOR-63).
namespace defence_sphere_look {
// Up to this many more rings on each side of the real one, at the edge.
constexpr int mostExtraRings = 2;
// How far apart the rings are, as a share of the distance to the centre:
// about a pixel apart, wherever the ship is.
constexpr float ringSpacingPerDistance = 0.0016f;
} // namespace defence_sphere_look

enum class Axis { X, Y, Z };

// The same position if it is inside the sphere; otherwise the nearest point
// on its limit (radius minus the edge margin), in the same direction from the
// centre. Applied after every movement, it lets the player slide along the
// edge instead of stopping dead.
Vec3 keepInside(const BoundsSphere& sphere, Vec3 position);

// `segments` points evenly spaced on the great circle of the sphere that goes
// round `axis`. Joined one after the other, and the last back to the first,
// they draw the circle.
std::vector<Vec3> circlePoints(const BoundsSphere& sphere, Axis axis, int segments);

// How strongly the edge warns at `position`: 0 farther than
// `warningDistance` from the edge, rising smoothly to 1 on the edge itself.
float edgeWarning(const BoundsSphere& sphere, Vec3 position, float warningDistance);

// The lines of a grid on the sphere: `meridians` from pole to pole, then
// `parallels` round it, each as its points in order. A meridian is open (its
// last point is a pole); a parallel closes back on its first point.
std::vector<std::vector<Vec3>> gridLines(const BoundsSphere& sphere, int meridians,
    int parallels, int segmentsPerLine);

// How visible the grid is at `point` of the edge, for a ship at `ship` with
// the edge warning `warning`: the warning itself near the ship, fading out
// farther along the edge.
float gridOpacityAt(Vec3 point, Vec3 ship, float warning);

// How bold the defence sphere's circles are for a ship `distanceFromCentre`
// away: 0 inside it, rising evenly to 1 at the edge of the exploration
// sphere.
float defenceSphereEmphasis(float distanceFromCentre, float defenceRadius, float explorationRadius);

// How many more rings are drawn on each side of each circle for `emphasis`.
int extraRingsFor(float emphasis);
