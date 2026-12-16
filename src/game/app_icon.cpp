#include "app_icon.h"

#include "meteoroid.h"
#include "sphere_mesh.h"
#include "vec3.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <set>
#include <utility>

namespace {

// The rock turned three quarters: round the vertical, then tipped forward.
Vec3 turned(Vec3 point)
{
    point = rotated(point, Vec3{0.0f, 1.0f, 0.0f}, app_icon::yaw);
    return rotated(point, Vec3{1.0f, 0.0f, 0.0f}, app_icon::pitch);
}

} // namespace

AppIcon makeAppIcon()
{
    using namespace app_icon;
    AppIcon icon;
    icon.tileLeft = (1.0f - tileSize) / 2.0f;
    icon.tileTop = icon.tileLeft;

    // The rock's points: the game's recipe on its fine grid, whose first
    // points are those of the coarser grid the lines follow.
    const MeteoroidShape rock = makeMeteoroidShape(MeteoroidSize::Large, rockSeed);
    const SphereMesh coarse = makeSphereMesh(wireSplits);
    std::vector<Vec3> points;
    for (std::size_t i = 0; i < coarse.points.size(); ++i) {
        points.push_back(turned(rock.points[i]));
    }

    // Each edge once.
    std::set<std::pair<unsigned short, unsigned short>> edges;
    for (const auto& triangle : coarse.triangles) {
        for (std::size_t k = 0; k < 3; ++k) {
            const unsigned short a = triangle[k];
            const unsigned short b = triangle[(k + 1) % 3];
            edges.insert({std::min(a, b), std::max(a, b)});
        }
    }

    // Seen from the front, centred on its own extent, as wide (or as tall)
    // as the rock's share.
    float left = 1e9f;
    float right = -1e9f;
    float bottom = 1e9f;
    float top = -1e9f;
    float nearest = -1e9f;
    float farthest = 1e9f;
    for (const Vec3& p : points) {
        left = std::min(left, p.x);
        right = std::max(right, p.x);
        bottom = std::min(bottom, p.y);
        top = std::max(top, p.y);
        nearest = std::max(nearest, p.z);
        farthest = std::min(farthest, p.z);
    }
    const float scale = rockShare * tileSize / std::max(right - left, top - bottom);
    const float midX = (left + right) / 2.0f;
    const float midY = (bottom + top) / 2.0f;
    const auto onIcon = [scale, midX, midY](const Vec3& p) {
        return std::pair<float, float>{0.5f + (p.x - midX) * scale, 0.5f - (p.y - midY) * scale};
    };
    for (const auto& [a, b] : edges) {
        const auto [x0, y0] = onIcon(points[a]);
        const auto [x1, y1] = onIcon(points[b]);
        const float depth = (points[a].z + points[b].z) / 2.0f;
        icon.lines.push_back({x0, y0, x1, y1, (depth - farthest) / (nearest - farthest)});
    }

    // A few stars, inside the rounded square and clear of its edge.
    std::mt19937 random(starSeed);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float margin = 0.05f;
    while (static_cast<int>(icon.stars.size()) < starCount) {
        const float x = icon.tileLeft + margin + unit(random) * (tileSize - 2.0f * margin);
        const float y = icon.tileTop + margin + unit(random) * (tileSize - 2.0f * margin);
        icon.stars.push_back({x, y, 0.002f + 0.004f * unit(random), 0.35f + 0.65f * unit(random)});
    }
    return icon;
}

bool insideTile(const AppIcon& icon, float x, float y)
{
    const float r = app_icon::cornerRadius;
    const float left = icon.tileLeft;
    const float top = icon.tileTop;
    const float right = left + app_icon::tileSize;
    const float bottom = top + app_icon::tileSize;
    if (x < left || x > right || y < top || y > bottom) {
        return false;
    }
    // Near a corner, inside its quarter circle.
    const float cx = std::clamp(x, left + r, right - r);
    const float cy = std::clamp(y, top + r, bottom - r);
    return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r;
}
