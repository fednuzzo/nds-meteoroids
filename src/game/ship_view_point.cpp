#include "ship_view_point.h"

ShipPose shipPoseOf(const FreeCamera& player)
{
    ShipPose pose;
    pose.position = player.position();
    pose.forward = player.forward();
    pose.up = normalized(cross(player.right(), player.forward()));
    return pose;
}

ViewPoint viewPointOf(const ShipPose& pose)
{
    ViewPoint view;
    view.eye = pose.toScene({0.0f, ship_view::eyeHeight, ship_view::eyeBehind});
    view.forward = pose.forward;
    view.up = pose.up;
    return view;
}
