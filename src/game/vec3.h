#pragma once

#include <cmath>

// A point or a direction in 3D space. Plain C++: the game logic uses this
// type, and only the drawing turns it into raylib's own vector type.
//
// Axes: X points right, Y points up, Z points towards the viewer (so looking
// "forward" at the start means looking towards -Z).
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    // Equal only if every axis is exactly the same.
    bool operator==(const Vec3&) const = default;
};

inline Vec3 operator+(Vec3 a, Vec3 b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 operator-(Vec3 a, Vec3 b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 operator*(Vec3 v, float factor)
{
    return {v.x * factor, v.y * factor, v.z * factor};
}

inline Vec3 operator*(float factor, Vec3 v)
{
    return v * factor;
}

inline float dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// The direction at right angles to both a and b.
inline Vec3 cross(Vec3 a, Vec3 b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

inline float length(Vec3 v)
{
    return std::sqrt(dot(v, v));
}

// The same direction with length 1. A zero vector stays zero.
inline Vec3 normalized(Vec3 v)
{
    const float size = length(v);
    if (size == 0.0f) {
        return {};
    }
    return v * (1.0f / size);
}

// `v` turned by `angle` radians round `axis` (Rodrigues' formula). Looking
// from the tip of the axis towards its foot, the turn is anticlockwise.
inline Vec3 rotated(Vec3 v, Vec3 axis, float angle)
{
    const Vec3 k = normalized(axis);
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return v * c + cross(k, v) * s + k * (dot(k, v) * (1.0f - c));
}
