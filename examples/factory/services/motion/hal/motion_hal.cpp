/**
 * @file  motion_hal.cpp
 * @brief The one object behind motion_service().
 */
#include "../shared_motion.h"

MotionSensor &motion_service()
{
    static SharedMotion shared(motion_part(), milliseconds_since_start);
    return shared;
}
