#pragma once

#include "vec3.h"

// The light of the scene: one source only, the sun, far away and still
// (ADR-12). It gives a direction, a warm colour, a strength and a faint
// ambient light, so that the side away from the sun is dark but not black.
// What stands still with respect to the sun (the planets, even while they
// spin) takes this light on its vertices, computed here; nothing needs a
// shader. Plain C++: no raylib here, so it can be tested without a window.

// A colour or an amount of light: red, green and blue, each from 0 up.
struct Rgb {
    float red = 0.0f;
    float green = 0.0f;
    float blue = 0.0f;
};

inline Rgb operator+(Rgb a, Rgb b)
{
    return {a.red + b.red, a.green + b.green, a.blue + b.blue};
}

inline Rgb operator*(Rgb colour, float factor)
{
    return {colour.red * factor, colour.green * factor, colour.blue * factor};
}

// A surface's colour lit by an amount of light, channel by channel.
inline Rgb operator*(Rgb a, Rgb b)
{
    return {a.red * b.red, a.green * b.green, a.blue * b.blue};
}

struct SceneLight {
    Vec3 sunPosition;
    Rgb sunColour{1.0f, 0.96f, 0.88f}; // a white just leaning to yellow
    float intensity = 1.0f;
    float ambient = 0.12f; // what still reaches the side in shadow
};

// The direction from `point` towards the sun, of length 1.
Vec3 directionToSun(const SceneLight& light, Vec3 point);

// How much light, and of what colour, reaches `point` on a surface whose
// outward direction there is `normal` (of length 1): the ambient light,
// plus the sun's light as strong as the surface faces it. A surface facing
// the sun gets all of it; one turned away gets the ambient light only.
Rgb lightAt(const SceneLight& light, Vec3 point, Vec3 normal);

// How strong the sun's glint is at `point`, seen from `eye`, on a shiny
// surface whose outward direction there is `normal` (of length 1): from 0
// to 1, strongest where the surface mirrors the sun straight into the eye,
// and sharper the higher `shininess` is. Nothing where the surface is
// turned away from the sun. Computed on the vertices too (ADR-12).
float shineAt(const SceneLight& light, Vec3 point, Vec3 normal, Vec3 eye, float shininess);
