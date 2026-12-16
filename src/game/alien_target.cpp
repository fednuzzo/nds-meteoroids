#include "alien_target.h"

#include "meteoroid_hits.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr float fullTurn = 2.0f * std::numbers::pi_v<float>;
constexpr float radiansPerDegree = std::numbers::pi_v<float> / 180.0f;

// Where a corner of the grid stands on the alien's face, before turning:
// the middle of the figure at the origin, its top up, at `z` front to back.
Vec3 onFace(GridPoint point, float z)
{
    using namespace alien_target;
    return {(static_cast<float>(point.column) - 0.5f * columns) * pixel,
        (0.5f * rows - static_cast<float>(point.row)) * pixel, z};
}

} // namespace

bool alienPixel(int row, int column)
{
    using namespace alien_target;
    if (row < 0 || row >= rows || column < 0 || column >= columns) {
        return false;
    }
    return figure[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] == '#';
}

std::vector<std::pair<GridPoint, GridPoint>> alienOutline()
{
    using namespace alien_target;
    std::vector<std::pair<GridPoint, GridPoint>> outline;
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (!alienPixel(row, column)) {
                continue;
            }
            const GridPoint topLeft{row, column};
            const GridPoint topRight{row, column + 1};
            const GridPoint bottomLeft{row + 1, column};
            const GridPoint bottomRight{row + 1, column + 1};
            if (!alienPixel(row - 1, column)) {
                outline.emplace_back(topLeft, topRight);
            }
            if (!alienPixel(row + 1, column)) {
                outline.emplace_back(bottomLeft, bottomRight);
            }
            if (!alienPixel(row, column - 1)) {
                outline.emplace_back(topLeft, bottomLeft);
            }
            if (!alienPixel(row, column + 1)) {
                outline.emplace_back(topRight, bottomRight);
            }
        }
    }
    return outline;
}

std::vector<std::pair<Vec3, Vec3>> alienEdges(const AlienTarget& alien)
{
    using namespace alien_target;
    const std::vector<std::pair<GridPoint, GridPoint>> outline = alienOutline();
    auto place = [&](Vec3 local) {
        return alien.position + rotated(local, {0.0f, 1.0f, 0.0f}, alien.spin);
    };

    std::vector<std::pair<Vec3, Vec3>> edges;
    // The outline, at the front and at the back.
    for (const float z : {0.5f * depth, -0.5f * depth}) {
        for (const auto& [from, to] : outline) {
            edges.emplace_back(place(onFace(from, z)), place(onFace(to, z)));
        }
    }
    // Front to back, wherever the outline turns: a corner where a side
    // across and a side up and down meet.
    std::vector<GridPoint> across;
    std::vector<GridPoint> upDown;
    for (const auto& [from, to] : outline) {
        auto& sides = from.row == to.row ? across : upDown;
        sides.push_back(from);
        sides.push_back(to);
    }
    std::vector<GridPoint> corners;
    for (const GridPoint& point : across) {
        const bool turns = std::find(upDown.begin(), upDown.end(), point) != upDown.end();
        if (turns && std::find(corners.begin(), corners.end(), point) == corners.end()) {
            corners.push_back(point);
        }
    }
    for (const GridPoint& corner : corners) {
        edges.emplace_back(place(onFace(corner, 0.5f * depth)), place(onFace(corner, -0.5f * depth)));
    }
    return edges;
}

bool laserHitsAlien(const Laser& laser, const AlienTarget& alien)
{
    return distanceToSegment(alien.position, laser.sweptFrom(), laser.head) <= alien_target::hitRadius;
}

AlienCourse::AlienCourse(const std::vector<Vec3>& positions)
{
    for (const Vec3& position : positions) {
        aliens_.push_back(AlienTarget{position});
    }
}

bool AlienCourse::update(float seconds, Lasers& lasers)
{
    const float turn = alien_target::spinDegreesPerSecond * radiansPerDegree * seconds;
    for (AlienTarget& alien : aliens_) {
        alien.spin = std::fmod(alien.spin + turn, fullTurn);
    }
    if (next_ >= aliens_.size()) {
        return false;
    }
    const std::vector<Laser>& flying = lasers.inFlight();
    for (std::size_t i = 0; i < flying.size(); ++i) {
        if (laserHitsAlien(flying[i], aliens_[next_])) {
            lasers.removeAt({i});
            aliens_[next_].hit = true;
            ++next_;
            return true;
        }
    }
    return false;
}

std::vector<AlienTarget> AlienCourse::shown() const
{
    const std::size_t count = next_ < aliens_.size() ? next_ + 1 : aliens_.size();
    return {aliens_.begin(), aliens_.begin() + static_cast<std::ptrdiff_t>(count)};
}

std::optional<AlienTarget> AlienCourse::next() const
{
    if (next_ >= aliens_.size()) {
        return std::nullopt;
    }
    return aliens_[next_];
}

int AlienCourse::hitCount() const
{
    return static_cast<int>(next_);
}

int AlienCourse::size() const
{
    return static_cast<int>(aliens_.size());
}

void AlienCourse::reset()
{
    for (AlienTarget& alien : aliens_) {
        alien.spin = 0.0f;
        alien.hit = false;
    }
    next_ = 0;
}
