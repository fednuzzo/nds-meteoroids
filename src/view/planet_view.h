#pragma once

#include "game/planet.h"
#include "game/planet_particles.h"
#include "game/planet_system.h"
#include "game/sun_light.h"

#include "raylib.h"

#include <vector>

// The planets as raylib meshes: both spheres of each planet, with the
// sun's light in the colour of every point (ADR-12). raylib's own shader
// draws the colours as they are, so no shader of ours is needed.
//
// The planets move and turn, so their light changes: whenever a planet's
// pose changes, its colours are worked out again and only they are sent to
// the graphics card. While the scene's time stands still, nothing is sent.

// The Earth is drawn in its own way (src/view/earth_view).

// Hands the planets to the graphics card: after InitWindow().
void loadPlanets(const std::vector<SystemPlanet>& planets);
// Lets them go: before CloseWindow().
void unloadPlanets();

// Draws the planets loaded, each in its pose (one pose for each planet, in
// the same order), lit by `light`. Call it inside BeginMode3D().
void drawPlanets(const std::vector<SystemPlanet>& planets, const std::vector<PlanetPose>& poses,
    const SceneLight& light);

// Draws the clouds and rings of the planets (one entry for each planet, in
// the same order) as soft lights, each as bright as the sun makes it, and
// the air of the Earth. Call it inside BeginMode3D(), after drawPlanets(),
// so the planets hide what lies behind them.
void drawPlanetParticles(const std::vector<SystemPlanet>& planets,
    const std::vector<PlanetPose>& poses, const std::vector<PlanetParticles>& particles,
    const SceneLight& light, const Camera3D& camera);
