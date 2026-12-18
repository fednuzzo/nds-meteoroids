#pragma once

#include "noise.h"
#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <string>
#include <vector>

// The world a map of defence protects (Federico's decisions, NDS-METEOR-109):
// a planet or a moon that fills the lower part of the view, under the
// defence sphere, while the meteoroids come from the sky above it.
// Plain C++: no raylib here, so it can be tested without a window. How it
// looks is drawn in src/view/world_view.
//
// What makes it look large or small is how much of the view it fills, and
// that is decided by its true size and by how high over it the battle is:
// an asteroid is a whole ball, the Moon a curved horizon, the Earth an
// almost flat one. It is drawn much nearer than it would truly be, at that
// same angle, which to the eye is the same thing.

struct DefendedWorld {
    std::string name;           // "Luna"
    float radiusKm = 1738.0f;
    float altitudeKm = 400.0f;  // how high over the ground the battle is
    unsigned int seed = 1969;   // of its ground
};

namespace defended_world {
// From the centre of the map to the ground right below, in the scene's
// units: ten times as far as the ship can fly, so the ground hardly shifts
// as it moves, yet near enough to see something fall on it.
constexpr float groundDistance = 2000.0f;
// How far under the level gaze the horizon lies ahead, whatever the size.
constexpr float horizonBelowDegrees = 8.0f;
// The visible cap: as many rings from the point right below out to the
// horizon, evenly spaced as the eye sees them, and as many sectors round.
constexpr int rings = 250;
constexpr int sectors = 1320;
// A few more rings beyond the horizon, this many degrees of ground: what
// shows over it as the ship climbs, and the mountains that stand behind it.
constexpr int ringsBeyond = 14;
constexpr float beyondDegrees = 5.0f;
// The cap is cut into slices, each small enough for one mesh.
constexpr int slices = 15;
} // namespace defended_world

// How wide the world looks from the battle: half the angle it fills.
float angularRadiusOf(const DefendedWorld& world);

// Where the world lies in the scene and how large it is drawn.
struct WorldPlace {
    Vec3 centre;
    float radius = 0.0f;
};

// The world's place under a map centred on `mapCentre`, for a player who
// first looks level towards -Z: below and a little ahead, so that its
// horizon lies horizonBelowDegrees under the gaze; right below when it is
// so large that it cannot lean any more.
WorldPlace placeOf(const DefendedWorld& world, Vec3 mapCentre);

// From the centre of the map to the horizon, in the scene's units. The sky
// must lie beyond it.
float horizonDistance(const DefendedWorld& world);

// The ground of the world: its height over the mean, in kilometres, and its
// own colour, before any light.
struct Ground {
    float heightKm = 0.0f;
    Rgb colour;
};

// The ground of a world like the Moon: pale, rugged highlands and dark,
// smoother seas of old lava a little lower, all pitted by craters of every
// size, with the proportions of the true ones: bowls when small, wide and
// shallow when large. The same seed always gives the same ground.
class MoonGround {
public:
    MoonGround(float radiusKm, unsigned int seed);

    // The ground in `direction` from the centre of the world, of length 1.
    Ground at(Vec3 direction) const;

private:
    // How much of a sea the place is: 0 highland, 1 sea.
    float seaAt(Vec3 placeKm) const;

    float radiusKm_;
    unsigned int seed_;
    Noise seas_;
    Noise relief_;
};

// How deep a crater `diameterKm` wide is on the Moon, in kilometres.
float craterDepthKm(float diameterKm);

// A slice of the visible cap: its points in the scene, with their colours
// already lit by the sun, and its triangles.
struct WorldSlice {
    std::vector<Vec3> points;
    std::vector<Rgb> colours;
    std::vector<std::array<unsigned short, 3>> triangles;
};

// A crater dug by something that fell: where, as a point on the ground, and
// how wide, in the scene's units.
struct WorldCrater {
    Vec3 at;
    float radius = 10.0f;
};

namespace world_crater {
// The pale dust thrown out of a fresh one reaches this many times its
// radius, in rays.
constexpr float dustReach = 4.5f;
} // namespace world_crater

// The part of the world that can be seen from the map, lit by a sun so far
// that its light is the same everywhere, coming from `towardsSun`. It keeps
// all its points, so that craters can be dug in it.
class WorldGround {
public:
    WorldGround(const DefendedWorld& world, Vec3 mapCentre, Vec3 towardsSun);

    const WorldPlace& place() const;
    // One of its defended_world::slices slices, as it is now. Its triangles
    // are always the same: without them it is ready much sooner.
    WorldSlice slice(int which, bool withTriangles = true) const;

    // Digs `crater`, as the ones that were there already: a bowl, a raised
    // rim, and bright dust around. Says which slices have changed.
    std::vector<int> dig(const WorldCrater& crater);

private:
    std::size_t indexOf(int ring, int sector) const;
    // The sun's light on one point, from the way the ground leans there.
    void lightUp(int ring, int sector);

    WorldPlace place_;
    float unitsPerKm_ = 1.0f;
    Vec3 up_;                    // from the world's centre to the map's
    SceneLight light_;
    Noise dust_;
    int ringCount_ = 0;
    // Ring after ring, each with all its sectors.
    std::vector<Vec3> points_;
    std::vector<Rgb> colours_;   // before any light
    std::vector<Rgb> lit_;
};

// All the slices of the ground just made.
std::vector<WorldSlice> makeWorldCap(const DefendedWorld& world, Vec3 mapCentre, Vec3 towardsSun);
