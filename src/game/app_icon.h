#pragma once

#include <vector>

// The app's icon, drawn by code when the game is built (NDS-METEOR-97): a
// meteoroid in glowing wireframe, turned three quarters, over a dark sky with
// a few stars, in the rounded square of macOS's icons. No image file goes
// into the repository. Here is its shape, in plain C++ with no raylib, so it
// can be tested; tools/make_icon.cpp paints it into the icon's pictures.
//
// Everything is measured on the icon's square, from 0 (left, top) to 1
// (right, bottom).

namespace app_icon {
// The rounded square of macOS's icons: 824 of 1024 pixels, corners of 185.
constexpr float tileSize = 824.0f / 1024.0f;
constexpr float cornerRadius = 185.0f / 1024.0f;
// How wide the rock is, as a share of the rounded square.
constexpr float rockShare = 0.66f;
// The rock: a large meteoroid from the game's recipe, with its outline drawn
// on a coarser grid of triangles than the game's, to keep the lines few.
constexpr unsigned int rockSeed = 97u;
constexpr int wireSplits = 1;
// How it is turned, in radians: round the vertical, then tipped forward.
constexpr float yaw = 0.6f;
constexpr float pitch = 0.45f;
constexpr int starCount = 26;
constexpr unsigned int starSeed = 1997u;
} // namespace app_icon

// One line of the wireframe on the icon's square, with how near the viewer it
// is: 1 at the front of the rock, 0 at its back.
struct IconLine {
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
    float nearness = 0.0f;
};

// A star of the sky behind the rock: where, how big and how bright (0 to 1).
struct IconStar {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 0.0f;
    float brightness = 0.0f;
};

struct AppIcon {
    float tileLeft = 0.0f; // the rounded square's left and top edges
    float tileTop = 0.0f;
    std::vector<IconLine> lines;
    std::vector<IconStar> stars;
};

// The icon, always the same.
AppIcon makeAppIcon();

// Whether the point (x, y) is inside the icon's rounded square.
bool insideTile(const AppIcon& icon, float x, float y);
