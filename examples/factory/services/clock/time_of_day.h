/**
 * @file  time_of_day.h
 * @brief The clock that goes on without power: hal/ reads the RTC. Nothing: it could not be read. What it gives may still
 *        be nonsense (is_real()).
 */
#pragma once

#include "local_time.h"

#include <optional>

class TimeOfDay {
public:
    virtual std::optional<LocalTime> read() = 0;

protected:
    ~TimeOfDay() = default;
};
