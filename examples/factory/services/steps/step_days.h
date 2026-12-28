/**
 * @file  step_days.h
 * @brief Which day a step belongs to: that of the date the watch had when it was walked.
 *
 * Besides today the days before it are kept (kept_days.h), for steps that are read later, for a clock that is corrected back
 * over midnight, and to be shown; after a wrong date the right day comes back. Every step is in one day only, or in none as
 * long as there is no date.
 */
#pragma once

#include "kept_days.h"

#include <cstdint>
#include <optional>

class StepDays {
public:
    static int32_t day_of(int64_t second);

    void restore(const KeptDays &kept) { kept_ = kept; }
    const KeptDays &kept() const { return kept_; }

    /* Seconds since the beginning of 1970, by the clock on the watch. Nothing: it has no time yet. Steps of that while wait
     * for the first date and belong to it. */
    void clock_shows(std::optional<int64_t> now);

    /* Seen from the time the clock showed last. Steps from before the last seven days are dropped. */
    void walked(uint32_t steps, uint32_t seconds_ago);

    bool has_undated() const { return undated_ > 0; }
    uint32_t today() const { return (kept_.today() ? kept_.today()->steps : 0) + undated_; }

private:
    KeptDays kept_;
    std::optional<int64_t> now_;
    uint32_t undated_ = 0;
};
