/**
 * @file  step_days.h
 * @brief Which day a step belongs to: that of the date the watch had when it was walked.
 *
 * Besides today it keeps one more day. After midnight that is yesterday, for steps that are read later and for a clock that
 * is corrected back over midnight; after a wrong date it is the day that comes back. Every step is in one day only, or in
 * none as long as there is no date.
 */
#pragma once

#include <cstdint>
#include <optional>

struct DayOfSteps {
    int32_t day;                /* since the beginning of 1970, by the date on the watch */
    uint32_t steps;
};

struct KeptDays {
    std::optional<DayOfSteps> today;        /* nothing: no date was known yet */
    std::optional<DayOfSteps> other;
};

class StepDays {
public:
    static int32_t day_of(int64_t second);

    void restore(const KeptDays &kept) { kept_ = kept; }
    const KeptDays &kept() const { return kept_; }

    /* Seconds since the beginning of 1970, by the clock on the watch. Nothing: it has no time yet. Steps of that while wait
     * for the first date and belong to it. */
    void clock_shows(std::optional<int64_t> now);

    /* Seen from the time the clock showed last. A day before today takes the place of an older one; steps from before both
     * days are dropped. */
    void walked(uint32_t steps, uint32_t seconds_ago);

    bool has_undated() const { return undated_ > 0; }
    uint32_t today() const { return (kept_.today ? kept_.today->steps : 0) + undated_; }

private:
    void turn_to(int32_t day);

    KeptDays kept_;
    std::optional<int64_t> now_;
    uint32_t undated_ = 0;
};
