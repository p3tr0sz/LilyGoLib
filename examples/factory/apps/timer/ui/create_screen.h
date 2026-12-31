/**
 * @file  create_screen.h
 * @brief The one screen of the app, without LVGL's types, for its description.
 */
#pragma once

#include "core/app/app_instance.h"

class Countdowns;                        /* services/clock/clock.h */

namespace timer {

AppInstance create_screen(Countdowns &timers);

}   // namespace timer
