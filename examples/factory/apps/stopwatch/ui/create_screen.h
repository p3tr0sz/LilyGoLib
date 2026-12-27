/**
 * @file  create_screen.h
 * @brief The one screen of the app, without LVGL's types, for its description.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/clock/clock.h"
#include "services/haptics/haptics.h"

namespace stopwatch {

AppInstance create_screen(LapStopwatch &stopwatch, Haptics &haptics);

}   // namespace stopwatch
