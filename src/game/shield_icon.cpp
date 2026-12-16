#include "shield_icon.h"

#include <cmath>

namespace {

// Where the straight sides end and the curves to the point begin.
constexpr float shoulder = 0.45f;
constexpr int curveSteps = 6;

Rgb mix(Rgb from, Rgb to, float share)
{
    return {from.red + (to.red - from.red) * share,
        from.green + (to.green - from.green) * share,
        from.blue + (to.blue - from.blue) * share};
}

} // namespace

Rgb shieldIconColour(const Shield& shield)
{
    using namespace shield_icon;
    if (shield.charged()) {
        return charged;
    }
    return mix(spent, nearly, shield.charge());
}

std::vector<IconPoint> shieldIconOutline()
{
    std::vector<IconPoint> outline{{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, shoulder}};
    // Down the right curve to the point, bulging outwards: a quarter of an
    // ellipse from the shoulder to the bottom middle.
    for (int step = 1; step <= curveSteps; ++step) {
        const float t = static_cast<float>(step) / static_cast<float>(curveSteps);
        const float angle = t * 1.5707964f;
        outline.push_back({0.5f + 0.5f * std::cos(angle), shoulder + (1.0f - shoulder) * std::sin(angle)});
    }
    // Up the left curve, the mirror of the right one.
    for (int step = curveSteps - 1; step >= 0; --step) {
        const float t = static_cast<float>(step) / static_cast<float>(curveSteps);
        const float angle = t * 1.5707964f;
        outline.push_back({0.5f - 0.5f * std::cos(angle), shoulder + (1.0f - shoulder) * std::sin(angle)});
    }
    return outline;
}

bool showShieldWarning(bool insideDefence)
{
    return !insideDefence;
}

std::vector<IconPoint> shieldWarningTriangle()
{
    return {{0.5f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
}
