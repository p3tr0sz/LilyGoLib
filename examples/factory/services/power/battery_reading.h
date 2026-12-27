/**
 * @file  battery_reading.h
 * @brief What to believe of the answers of a power chip.
 */
#pragma once

#include "power.h"

struct PowerChipAnswer {
    uint32_t battery_mv;            /* 0: it says nothing */
    bool is_battery_missing;        /* it says so. Some measure a voltage all the same */
    bool knows_usb;
    bool has_voltage_at_usb;
    bool gives_power_out;           /* at the USB port, as the pager can: the voltage there is its own */
};

BatteryReading battery_reading_of(const PowerChipAnswer &answer);
