/**
 * @file  low_battery_wiring.h
 * @brief Connects the low-battery warning (services/power/low_battery.h, shell/low_battery_page.h) to the battery, the
 *        display and the power chip.
 */
#pragma once

#include "services/power/low_battery.h"

void low_battery_start();       /* once, when the shell stands: from now on an almost empty battery is noticed */

#ifndef ARDUINO
/* For tests, which do not wait for minutes. Starts from the beginning: a page that is open closes. */
void sim_set_low_battery_times(const LowBatteryTimes &times);
bool sim_is_low_battery_shown();
uint32_t sim_low_battery_seconds_left();
#endif
