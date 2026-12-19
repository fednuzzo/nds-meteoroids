#pragma once

#include "game/vec3.h"

#include <optional>
#include <string>

// How the viewer looks at a model: going round it, always at its middle,
// and what is shown (NDS-METEOR-118). It is saved as it changes, so that
// the very same picture can be drawn again, by whoever made the model.
// Plain C++: no raylib here, so it can be tested without a window.
struct OrbitView {
    static constexpr float highestPitch = 89.0f;
    static constexpr float nearest = 0.6f; // times the model's size
    static constexpr float farthest = 8.0f;

    float yaw = 35.0f;      // degrees round the model: 0 in front of it, 90 on its right
    float pitch = 20.0f;    // degrees over it; under it if negative
    float distance = 1.9f;  // from its middle, times the model's size
    bool wires = false;     // its net of lines
    bool previous = false;  // the version before, in place of this one
    bool sunBehind = false; // the sun behind the eye, rather than where the game has it
    bool inGame = false;    // from where the player sees the ship in the game

    // Goes round by so many degrees, never over the top.
    void turn(float yawDegrees, float pitchDegrees);
    // Nearer by as many notches of the wheel, or farther if negative.
    void zoom(float notches);

    // Where the eye is, for a model of that middle and size.
    Vec3 eye(Vec3 middle, float size) const;

    bool operator==(const OrbitView&) const = default;
};

std::string toText(const OrbitView& view);
std::optional<OrbitView> orbitViewFrom(const std::string& text);

// How far apart the lines of the grid are, in metres, for a model so many
// metres long: 1, 10 or 100, so that there are neither too few nor too many.
// Every fifth line is bolder.
float gridStepMetres(float modelMetres);
