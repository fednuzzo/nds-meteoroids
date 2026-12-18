#pragma once

#include "meteoroid.h"

// Two meteoroids that touch bounce off each other (Federico's decision):
// they neither break nor vanish. They push apart along the line between
// their centres, like two balls, the larger one turning less and the
// smaller one more, as their weights say (which grow with their volume);
// afterwards each flies on at the speed of its size, so the small ones stay
// the fast ones.
// Plain C++: no raylib here, so it can be tested without a window.

// Whether the two touch: their centres are nearer than their radii summed.
bool touching(const Meteoroid& a, const Meteoroid& b);

// Bounces `a` and `b` off each other if they touch and are coming together:
// a springy knock along the line between their centres, each one then back
// to the speed of its size, and both pushed apart just enough that they no
// longer overlap, the lighter one the more. Two that are already moving
// apart, such as the pieces of a meteoroid just broken, are left alone.
// Says whether they bounced. A hard one (huge or colossal) is not moved by
// the others.
bool bounce(Meteoroid& a, Meteoroid& b);

// After `light` has bounced off `heavy`, a hard one that fills much of the
// corridor, it does not go back up where it came from: it slides round it
// and on down, towards `flow`.
void slideRound(Meteoroid& light, const Meteoroid& heavy, Vec3 flow);

// For `seconds`, turns one that is going round another back towards `flow`,
// until it falls that way again.
void comeBackTo(Meteoroid& swerving, Vec3 flow, float seconds);

// Bounces `meteoroid` off a sphere that nothing can push, such as the ship's
// shield or hull, moving at `sphereVelocity`: if they touch and are closing
// in on each other (the meteoroid coming at the sphere, or the sphere
// running into the meteoroid), its way is mirrored on the sphere's surface
// like a ball off a wall, it goes back to the speed of its size, and it is
// pushed out just enough. A hard one (huge or colossal) goes on as if
// nothing had happened: it is the sphere that must give way. Says whether
// they knocked.
bool bounceOffSphere(Meteoroid& meteoroid, Vec3 centre, float radius, Vec3 sphereVelocity = {});
