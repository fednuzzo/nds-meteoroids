#pragma once

#include <random>

// The faint colour of a star's light. Most stars are white; some lean a
// little towards blue or yellow, a few towards violet or red. The colours
// are only hinted: every tint stays close to white, so the sky looks varied
// without looking painted. Plain C++: no raylib here, so it can be tested
// without a window.

struct StarTint {
    float red = 1.0f;   // 0 to 1
    float green = 1.0f; // 0 to 1
    float blue = 1.0f;  // 0 to 1
};

// The tints a star can have.
constexpr StarTint whiteStar{1.0f, 1.0f, 1.0f};
constexpr StarTint bluishStar{0.80f, 0.88f, 1.0f};
constexpr StarTint yellowishStar{1.0f, 0.94f, 0.78f};
constexpr StarTint violetStar{0.90f, 0.82f, 1.0f};
constexpr StarTint reddishStar{1.0f, 0.80f, 0.78f};

// A tint drawn at random: out of every 100 stars, about 55 white, 20 bluish,
// 15 yellowish, 5 violet and 5 reddish. The same generator state always
// gives the same tint.
StarTint randomStarTint(std::mt19937& random);
