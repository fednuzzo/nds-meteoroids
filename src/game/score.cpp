#include "score.h"

#include <algorithm>
#include <array>
#include <format>

namespace {

constexpr std::array<int, meteoroidSizeCount> pointsBySize = {500, 200, 50, 100, 150, 200, 250};

} // namespace

int pointsFor(MeteoroidSize size)
{
    return pointsBySize[static_cast<std::size_t>(size)];
}

int pointsFor(MeteoroidSize size, bool insideDefence)
{
    const int full = pointsFor(size);
    return insideDefence ? full : full / 2;
}

void Score::add(int points)
{
    value_ = std::min(value_ + std::max(points, 0), score::highest);
}

long long Score::value() const
{
    return value_;
}

void Score::reset()
{
    value_ = 0;
}

std::string scoreText(long long value)
{
    return std::format("{:0{}}", std::clamp(value, 0LL, score::highest), score::digits);
}
