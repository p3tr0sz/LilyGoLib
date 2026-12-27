#include "background_steps.h"

namespace {

bool is_same(const std::optional<DayOfSteps> &a, const std::optional<DayOfSteps> &b)
{
    return a.has_value() == b.has_value() && (!a || (a->day == b->day && a->steps == b->steps));
}

}   // namespace

void BackgroundSteps::start(bool is_on)
{
    if (!parts_.can_count) return;
    saved_ = parts_.store.days();
    days_.restore(saved_);
    saved_switch_ = is_on_ = is_on;
}

bool BackgroundSteps::switch_on()
{
    if (!parts_.can_count) return false;
    is_on_ = true;
    count_if_possible();
    return save_switch();
}

bool BackgroundSteps::switch_off()
{
    is_on_ = false;
    if (is_counting_) {
        is_counting_ = false;
        parts_.part.switch_off();
        chip_total_.forget();
        save_now();
    }
    return save_switch();
}

bool BackgroundSteps::save_switch()
{
    if (saved_switch_ == is_on_) return true;
    const bool is_saved = parts_.store.save_switch(is_on_);
    saved_switch_ = is_saved ? std::optional<bool>(is_on_) : std::nullopt;
    return is_saved;
}

void BackgroundSteps::count_if_possible()
{
    if (!is_on_ || is_counting_ || !parts_.part.is_ready()) return;
    if (since_refusal_ && since_refusal_->elapsed(parts_.clock()) < TRY_AGAIN_MS) return;
    since_refusal_.reset();
    is_counting_ = parts_.part.switch_on(*this);
    if (is_counting_) return;
    since_refusal_.emplace().start(parts_.clock());
}

std::optional<uint32_t> BackgroundSteps::today()
{
    if (!is_counting_) return std::nullopt;
    days_.clock_shows(parts_.time_of_day());
    return days_.today();
}

void BackgroundSteps::steps_reported(const StepReport &report)
{
    const uint32_t steps = chip_total_.new_steps(report.total);
    if (steps == 0) return;
    if (!is_reading_queue_) days_.clock_shows(parts_.time_of_day());
    days_.walked(steps, report.seconds_ago);
}

/* A night can leave hundreds of reports: the clock, which is on the same bus, is read once for all of them. */
void BackgroundSteps::read_queue()
{
    must_read_queue_ = false;
    if (!parts_.part.is_ready()) return;
    if (is_counting_) days_.clock_shows(parts_.time_of_day());
    is_reading_queue_ = true;
    parts_.part.read_queue();
    is_reading_queue_ = false;
}

void BackgroundSteps::poll()
{
    if (must_read_queue_) read_queue();
    count_if_possible();
    save_from_time_to_time();
}

bool BackgroundSteps::is_worth_saving() const
{
    const KeptDays &now = days_.kept();
    if (!now.today) return false;
    if (!saved_.today || saved_.today->day != now.today->day) return true;
    return now.today->steps >= saved_.today->steps + SAVE_AFTER_STEPS;
}

void BackgroundSteps::save_from_time_to_time()
{
    if (!is_worth_saving()) return;
    if (since_last_save_ && since_last_save_->elapsed(parts_.clock()) < SAVE_EVERY_MS) return;
    since_last_save_.emplace().start(parts_.clock());
    save_now();
}

bool BackgroundSteps::save_now()
{
    const KeptDays &now = days_.kept();
    if (is_same(now.today, saved_.today) && is_same(now.other, saved_.other)) return true;
    if (!parts_.store.save_days(now)) return false;
    saved_ = now;
    return true;
}
