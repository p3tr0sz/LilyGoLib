/**
 * @file  dial_screen.h
 * @brief The only screen of the app: the dial and three numbers, or a message when the sensor does not answer.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/motion/motion.h"

namespace motion_sensor {

/* The sensor is on from here until the screen is destroyed, also when it could not be built. */
AppInstance create_dial_screen(MotionSensor &sensor);

}   // namespace motion_sensor
