/**
 * @file  alarm_rule.h
 * @brief When an alarm rings: the one rule behind "is it due", "rings in" and the wake-up from sleep.
 */
#pragma once

#include "clock.h"
#include "local_time.h"

bool is_real(const Alarm &alarm);       /* its hour and minute exist */

/* The first minute later than `after` in which it rings. Nothing: it is off, or not real. */
std::optional<LocalMinute> next_ring(const Alarm &alarm, LocalMinute after);
