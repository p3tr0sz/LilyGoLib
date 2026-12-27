#include "ball_place.h"

#include <cmath>

namespace motion_sensor {

BallPlace ball_place(float roll, float pitch, int32_t free_radius)
{
    float x = pitch, y = 2 * roll;
    const float distance = std::hypot(x, y);
    if (distance > free_radius) {
        x *= free_radius / distance;
        y *= free_radius / distance;
    }
    return { static_cast<int32_t>(x), static_cast<int32_t>(y) };
}

}   // namespace motion_sensor
