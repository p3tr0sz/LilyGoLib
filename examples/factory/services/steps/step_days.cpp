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
    turn_to(day_of(*now));
    kept_.today->steps += std::exchange(undated_, 0);
}

void StepDays::turn_to(int32_t day)
{
    if (kept_.today && kept_.today->day == day) return;
    if (kept_.other && kept_.other->day == day) {
        std::swap(kept_.today, kept_.other);
        return;
    }
    /* A day without steps is no loss: so a clock that passes several wrong dates still finds the real one. */
    if (kept_.today && kept_.today->steps > 0) kept_.other = kept_.today;
    kept_.today = DayOfSteps{ day, 0 };
}

void StepDays::walked(uint32_t steps, uint32_t seconds_ago)
{
    if (!now_) {
        undated_ += steps;
        return;
    }
    const int32_t day = day_of(*now_ - seconds_ago);
    if (kept_.today->day == day) kept_.today->steps += steps;
    else if (kept_.other && kept_.other->day == day) kept_.other->steps += steps;
    else if (!kept_.other || kept_.other->day < day) kept_.other = DayOfSteps{ day, steps };
}
