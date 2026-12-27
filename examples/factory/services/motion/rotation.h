/**
 * @file  rotation.h
 * @brief From the rotation that the chip measures to the three angles that people and the old users see.
 */
#pragma once

struct Rotation {
    float x, y, z, w;               /* a quaternion of length 1, give or take the rounding of the chip */
};

struct RotationAngles {
    float roll, pitch, heading;     /* degrees; pitch from -90 to 90, the others from -180 to 180 */
};

RotationAngles angles_of(const Rotation &rotation);
