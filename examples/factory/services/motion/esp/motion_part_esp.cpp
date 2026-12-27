/**
 * @file  motion_part_esp.cpp
 * @brief The BHI260AP or BMA423 of the board, which hal_interface.cpp drives.
 */
#ifdef ARDUINO
#include "../motion_part.h"

#include "hal_interface.h"

namespace {

class BoardSensor final : public MotionPart {
public:
    bool is_ready() override { return hw_imu_is_ready(); }
    bool switch_on() override { return hw_imu_switch_on(); }
    void switch_off() override { hw_imu_switch_off(); }

    MotionReading last_reading() override
    {
        imu_params_t last;
        hw_imu_last_reading(last);
        MotionReading reading;
        reading.angle_count = last.angle_sequence;
        reading.roll = last.roll;
        reading.pitch = last.pitch;
        reading.heading = last.heading;
        reading.measured_ms = last.angle_ms;
        if (last.accel_valid) reading.acceleration = Acceleration{ last.accel_x, last.accel_y, last.accel_z };
        return reading;
    }
};

}   // namespace

MotionPart &motion_part()
{
    static BoardSensor sensor;
    return sensor;
}
#endif
