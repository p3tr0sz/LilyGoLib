/**
 * @file  create_screen.h
 * @brief The one screen of the app, without LVGL's types, for its description.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "core/app/app_instance.h"

namespace timer {

AppInstance create_screen(const TimerSession &session);

}   // namespace timer
