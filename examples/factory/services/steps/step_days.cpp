#include "step_days.h"

#include <utility>

int32_t StepDays::day_of(int64_t second)
{
    constexpr int64_t A_DAY = 24 * 60 * 60;
    return static_cast<int32_t>(second / A_DAY);
}

void StepDays::clock_shows(std::optional<int64_t> now)
{
    now_ = now;
    if (!now) return;
    const int32_t today = day_of(*now);
    kept_.turn_to(today);
    kept_.add_steps(today, std::exchange(undated_, 0));
}

void StepDays::walked(uint32_t steps, uint32_t seconds_ago)
{
    if (now_) kept_.add_steps(day_of(*now_ - seconds_ago), steps);
    else undated_ += steps;
}
