#include "orbit_view.h"

#include <algorithm>
#include <cmath>
#include <sstream>

void OrbitView::turn(float yawDegrees, float pitchDegrees)
{
    yaw = std::remainder(yaw + yawDegrees, 360.0f);
    pitch = std::clamp(pitch + pitchDegrees, -highestPitch, highestPitch);
}

void OrbitView::zoom(float notches)
{
    distance = std::clamp(distance * std::pow(0.9f, notches), nearest, farthest);
}

Vec3 OrbitView::eye(Vec3 middle, float size) const
{
    constexpr float degrees = 3.14159265f / 180.0f;
    const float level = std::cos(pitch * degrees);
    // In front of the model is -Z, the way it points; its right is +X.
    const Vec3 way{level * std::sin(yaw * degrees), std::sin(pitch * degrees),
        -level * std::cos(yaw * degrees)};
    return middle + way * (distance * size);
}

std::string toText(const OrbitView& view)
{
    std::ostringstream text;
    text.precision(9);
    text << view.yaw << ' ' << view.pitch << ' ' << view.distance << ' ' << view.wires << ' '
         << view.previous << ' ' << view.sunBehind << ' ' << view.inGame << '\n';
    return text.str();
}

std::optional<OrbitView> orbitViewFrom(const std::string& text)
{
    std::istringstream in(text);
    OrbitView view;
    if (!(in >> view.yaw >> view.pitch >> view.distance >> view.wires >> view.previous
            >> view.sunBehind >> view.inGame)) {
        return std::nullopt;
    }
    return view;
}

float gridStepMetres(float modelMetres)
{
    return modelMetres <= 40.0f ? 1.0f : modelMetres <= 400.0f ? 10.0f : 100.0f;
}
