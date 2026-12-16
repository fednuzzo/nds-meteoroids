#pragma once

#include "lasers.h"
#include "vec3.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

// The aliens of the tutorial (Federico's decision, NDS-METEOR-67): a third
// kind of indicator, a little pixel monster in the style of the early
// eighties, ours and drawn on a grid of 11 by 8, to be hit with the lasers.
// Each pixel is a small cube, so the figure has a thickness, like a biscuit
// cut out of dough; in wireframe only the outline of the figure is drawn,
// front and back, joined at its corners. It turns slowly on itself, yellow
// until a laser hits it, then green, like the buoys (src/game/buoy).
// Plain C++: no raylib here, so it can be tested without a window.

namespace alien_target {
// The figure, row by row from the top: '#' a pixel, '.' an empty one.
constexpr int columns = 11;
constexpr int rows = 8;
constexpr std::array<std::string_view, rows> figure{
    "....###....",
    "..#######..",
    ".#########.",
    ".##..#..##.",
    ".#########.",
    "..##.#.##..",
    ".#..#.#..#.",
    "#.#.....#.#",
};
// The side of a pixel in the scene's units: the alien is 4.4 wide and 3.2
// tall, a little more than a buoy, well in sight from 30 units away.
constexpr float pixel = 0.4f;
// How thick it is, front to back.
constexpr float depth = 2.0f * pixel;
// How fast it turns on itself, round the scene's vertical, like a buoy.
constexpr float spinDegreesPerSecond = 45.0f;
// A laser passing this near its middle hits it: half its width.
constexpr float hitRadius = 0.5f * columns * pixel;
} // namespace alien_target

struct AlienTarget {
    Vec3 position{};
    float spin = 0.0f; // how far it has turned on itself, in radians
    bool hit = false;  // a laser has hit it: it stays green from now on
};

// A corner of the figure's grid: `row` from 0 at the top to rows at the
// bottom, `column` from 0 at the left to columns at the right.
struct GridPoint {
    int row = 0;
    int column = 0;
    bool operator==(const GridPoint&) const = default;
};

// Whether the pixel at `row` and `column` is part of the figure; outside
// the grid nothing is.
bool alienPixel(int row, int column);

// The outline of the figure on its grid: every side of a pixel that borders
// an empty one or the grid's edge, as a step from one corner to the next.
std::vector<std::pair<GridPoint, GridPoint>> alienOutline();

// The wireframe of the alien: the outline at its front and at its back, and
// the lines joining them wherever the outline turns a corner, each as its
// two ends in the scene, turned as far as the alien has turned.
std::vector<std::pair<Vec3, Vec3>> alienEdges(const AlienTarget& alien);

// Whether `laser`, in its last move, passed within alien_target::hitRadius
// of the alien's middle.
bool laserHitsAlien(const Laser& laser, const AlienTarget& alien);

// A row of aliens hit in order: only the one whose turn it is counts, and
// the later ones are not shown yet.
class AlienCourse {
public:
    AlienCourse() = default;
    // Aliens waiting at `positions`, in that order.
    explicit AlienCourse(const std::vector<Vec3>& positions);

    // Turns them all for `seconds` of the scene's time, then says whether a
    // laser has hit the alien whose turn it is: the laser vanishes, the
    // alien turns green and the next one shows.
    bool update(float seconds, Lasers& lasers);

    // The aliens shown: those hit and the one whose turn it is.
    std::vector<AlienTarget> shown() const;
    // The alien whose turn it is, if any is left.
    std::optional<AlienTarget> next() const;
    int hitCount() const;
    int size() const;

    // All yellow again and facing forward, the first one next.
    void reset();

private:
    std::vector<AlienTarget> aliens_;
    std::size_t next_ = 0;
};
