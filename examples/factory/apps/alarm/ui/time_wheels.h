/**
 * @file  time_wheels.h
 * @brief The page with the wheels for hour and minute, for a new alarm as for one that is there.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"
#include "ui_kit/wheel_page.h"

namespace alarms {

inline void open_time_wheels(WheelPage &page, lv_obj_t *from, const char *title, const Alarm &alarm)
{
    constexpr int32_t WIDTH = 130;
    page.open(from, title, LV_SYMBOL_OK, { Wheel::of_numbers(0, 24, alarm.hour, WIDTH), Wheel::of_numbers(0, 60, alarm.minute, WIDTH) },
              BetweenWheels::Colon);
}

}   // namespace alarms
