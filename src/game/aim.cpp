#include "aim.h"

Vec3 aimPoint(const ShipModel& model, const ShipPose& pose)
{
    const Vec3 between = (model.guns[0].muzzle + model.guns[1].muzzle) * 0.5f;
    return pose.toScene(between) + pose.forward * aimDistance;
}
