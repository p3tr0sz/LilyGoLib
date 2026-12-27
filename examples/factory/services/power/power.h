/**
 * @file  power.h
 * @brief The battery as the watch reads it, and who needs the watch to stay on for a moment.
 */
#pragma once

#include <cstdint>

struct BatteryReading {
    uint16_t millivolts;        /* 0: not known, because there is no battery or the power chip does not answer */
    bool has_usb;
};

/* A few reads on the I2C bus: UI thread, and not more often than every few seconds. */
BatteryReading read_battery();

/* The watch does not switch itself off for as long as one of these exists: something is written that would be worth nothing
 * half done. Only for what ends by itself within minutes, as the battery goes on emptying. On the stack of whoever writes; any
 * task. A person can still switch the watch off. */
class PowerStaysOn {
public:
    PowerStaysOn();
    ~PowerStaysOn();
    PowerStaysOn(const PowerStaysOn &) = delete;
    PowerStaysOn &operator=(const PowerStaysOn &) = delete;
};

/* Nobody has a PowerStaysOn. */
bool power_may_go_off();
