/**
 * @file  power.h
 * @brief The battery as the watch reads it, and who needs the watch to stay on for a moment.
 */
#pragma once

#include "core/time/elapsed_time.h"

#include <cstdint>
#include <optional>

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

/* A PowerStaysOn for a file that comes in piece by piece from somebody who may go away without a word.
 * One task. Whoever has it calls look() a few times a second, and done() when nobody will any more. */
class PowerWhileGrowing {
public:
    void look(uint32_t size, uint32_t now_ms);
    void done() { stays_on_.reset(); size_.reset(); }

private:
    static constexpr uint32_t GIVEN_UP_AFTER_MS = 10 * 1000;      /* without a new piece */

    std::optional<PowerStaysOn> stays_on_;
    std::optional<uint32_t> size_;
    ElapsedTime since_piece_;
};

/* Nobody has a PowerStaysOn. */
bool power_may_go_off();
