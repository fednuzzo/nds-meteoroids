#pragma once

#include "meteoroid.h"

#include <string>

// The score (Federico's decision, NDS-METEOR-66): every meteoroid a laser
// hits is worth the points of its size, half of them while the ship is out
// of the defence sphere. Shown top right like an old arcade: eight digits,
// from 00000000.
// Plain C++: no raylib here, so it can be tested without a window.

namespace score {
// The most the score can show: eight nines. It stays there.
constexpr long long highest = 99'999'999;
constexpr int digits = 8;
} // namespace score

// The points a meteoroid of `size` is worth when hit, or broken if it takes
// several hits: 500 for a colossal one, 200 for a huge one, 50 for a large
// one, then 50 more for each size down, up to 250 for a tiny one.
int pointsFor(MeteoroidSize size);

// The same, for a ship `insideDefence` or not: half out of the defence sphere.
int pointsFor(MeteoroidSize size, bool insideDefence);

// The score of a game: it only grows, up to score::highest, until reset.
class Score {
public:
    void add(int points);
    long long value() const;
    void reset();

private:
    long long value_ = 0;
};

// The score as shown: eight digits, zeros in front.
std::string scoreText(long long value);
