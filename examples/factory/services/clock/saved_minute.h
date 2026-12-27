/**
 * @file  saved_minute.h
 * @brief The minute after which a saved alarm counts: which of these from settings.json can be true.
 */
#pragma once

#include "local_time.h"

#include <optional>

/* An RTC without power starts in 2000, a system clock in 1970; the watch can be set to 2024 and later. So a time before
 * that says that the clock was not set yet. */
bool is_known(LocalMinute minute);

/* `saved` before the start of the watch, seen from the first known time after it. Not when it lies in the future, except
 * for a small correction of the clock, or when more than a year went by: then one of the two is wrong. */
bool still_counts(const std::optional<LocalMinute> &saved, LocalMinute now);

/* It is up to a day ahead: a clock that is behind may still be set to a later time. */
bool may_count_later(const std::optional<LocalMinute> &saved, LocalMinute now);
