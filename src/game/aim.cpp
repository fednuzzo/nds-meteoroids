#include "aim.h"

#include <optional>

Vec3 aimPoint(const ShipModel& model, const ShipPose& pose)
{
    const Vec3 between = (model.guns[0].muzzle + model.guns[1].muzzle) * 0.5f;
    return pose.toScene(between) + pose.forward * aimDistance;
}

Vec3 firingPoint(Vec3 eye, Vec3 aim, const std::vector<AimTarget>& targets, float nearest)
{
    const Vec3 way = normalized(aim - eye);
    std::optional<float> found;
    for (const AimTarget& target : targets) {
        const Vec3 to = target.centre - eye;
        const float along = dot(to, way);
        if (along >= nearest && length(to - way * along) <= target.radius
            && (!found || along < *found)) {
            found = along;
        }
    }
    return found ? eye + way * *found : aim;
}
