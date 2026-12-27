#include "background_steps.h"

#include "core/lifecycle/lifecycle_log.h"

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
        if (reads_left_ > 0) read_queue();
        is_counting_ = false;
        parts_.part.switch_off();
        chip_total_.forget();
        write();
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
    if (!is_counting_) {
        since_refusal_.emplace().start(parts_.clock());
        if (!is_refusal_in_log_) lifecycle_log("steps: the sensor refuses to count");
    }
    is_refusal_in_log_ = !is_counting_;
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

void BackgroundSteps::watch_was_asleep()
{
    reads_left_ = READS_AFTER_SLEEP;
    since_failed_read_.reset();
}

void BackgroundSteps::read_queue_if_due()
{
    if (reads_left_ == 0) return;
    if (since_failed_read_ && since_failed_read_->elapsed(parts_.clock()) < READ_AGAIN_MS) return;
    read_queue();
}

/* A night can leave hundreds of reports: the clock, which is on the same bus, is read once for all of them. */
void BackgroundSteps::read_queue()
{
    reads_left_--;
    if (!parts_.part.is_ready()) {
        reads_left_ = 0;                    /* nothing waits in a sensor that is not prepared */
        return;
    }
    if (is_counting_) days_.clock_shows(parts_.time_of_day());
    is_reading_queue_ = true;
    const bool is_read = parts_.part.read_queue();
    is_reading_queue_ = false;
    if (is_read) {
        reads_left_ = 0;
        is_failed_read_in_log_ = false;
        return;
    }
    since_failed_read_.emplace().start(parts_.clock());
    if (reads_left_ > 0 || is_failed_read_in_log_) return;
    lifecycle_log("steps: the sensor's queue cannot be read");
    is_failed_read_in_log_ = true;
}

void BackgroundSteps::poll()
{
    read_queue_if_due();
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
    write();
}

bool BackgroundSteps::save_now()
{
    if (reads_left_ > 0) read_queue();
    if (days_.has_undated()) days_.clock_shows(parts_.time_of_day());
    return write() && !days_.has_undated();
}

bool BackgroundSteps::write()
{
    const KeptDays &now = days_.kept();
    if (is_same(now.today, saved_.today) && is_same(now.other, saved_.other)) return true;
    if (!parts_.store.save_days(now)) return false;
    saved_ = now;
    return true;
}
