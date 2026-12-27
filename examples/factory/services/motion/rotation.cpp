#include "rotation.h"

#include <algorithm>
#include <cmath>

static float in_degrees(double radians)
{
    return static_cast<float>(radians * (180.0 / 3.14159265358979323846));
}

RotationAngles angles_of(const Rotation &rotation)
{
    const float x = rotation.x, y = rotation.y, z = rotation.z, w = rotation.w;
    /* Rounded, it can be a little over 1 when the watch stands upright, and asin() has no answer to that. */
    const float sine_of_pitch = std::clamp(2 * (w * y - z * x), -1.0f, 1.0f);
    return {
        in_degrees(std::atan2(double(2 * (w * x + y * z)), double(1 - 2 * (x * x + y * y)))),
        in_degrees(std::asin(double(sine_of_pitch))),
        in_degrees(std::atan2(double(2 * (w * z + x * y)), double(1 - 2 * (y * y + z * z)))),
    };
}
