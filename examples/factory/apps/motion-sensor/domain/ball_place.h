/**
 * @file  ball_place.h
 * @brief Where the ball lies on the dial.
 */
#pragma once

#include <cstdint>

namespace motion_sensor {

struct BallPlace {
    int32_t x, y;           /* pixels from the middle, to the right and down */
};

/* A pixel to the right for each degree of pitch, two down for each of roll. Its middle goes at most `free_radius` pixels
 * from that of the dial, and stays in the same direction there. The angles are finite. */
BallPlace ball_place(float roll, float pitch, int32_t free_radius);

}   // namespace motion_sensor
