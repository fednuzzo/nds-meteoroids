#include "free_camera.h"

#include <algorithm>
#include <cmath>

namespace {

const Vec3 worldUp{0.0f, 1.0f, 0.0f};

} // namespace

void FreeCamera::update(const CameraInput& input, float seconds)
{
    // Turn first, so the movement goes where the camera now looks.
    yaw_ += input.lookRight * lookSensitivity;
    pitch_ += input.lookUp * lookSensitivity;
    pitch_ = std::clamp(pitch_, -maxPitch, maxPitch);

    position_ = position_ + moveDirection(input) * (moveSpeed * seconds);
}

Vec3 FreeCamera::moveDirection(const CameraInput& input) const
{
    Vec3 direction = forward() * input.forward
        + right() * input.right
        + worldUp * input.up;

    // Pressing two keys together (forward and right, say) must not go faster.
    if (length(direction) > 1.0f) {
        direction = normalized(direction);
    }
    return direction;
}

Vec3 FreeCamera::position() const
{
    return position_;
}

void FreeCamera::setPosition(Vec3 position)
{
    position_ = position;
}

float FreeCamera::yaw() const
{
    return yaw_;
}

float FreeCamera::pitch() const
{
    return pitch_;
}

Vec3 FreeCamera::forward() const
{
    return {
        std::sin(yaw_) * std::cos(pitch_),
        std::sin(pitch_),
        -std::cos(yaw_) * std::cos(pitch_),
    };
}

Vec3 FreeCamera::right() const
{
    return {std::cos(yaw_), 0.0f, std::sin(yaw_)};
}
