#include "background_steps.h"

#include "core/lifecycle/lifecycle_log.h"

#include <cstdio>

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
        if (queue_waits_) read_queue();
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
    if (is_counting_) {
        until_first_report_.emplace().start(parts_.clock());
    } else {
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

std::optional<LastDays> BackgroundSteps::last_days()
{
    if (!parts_.can_count) return std::nullopt;
    const std::optional<int64_t> now = parts_.time_of_day();
    if (is_counting_) days_.clock_shows(now);
    if (!now) return std::nullopt;
    return days_.kept().last_days(StepDays::day_of(*now));
}

/* The sensor tells its count as soon as it is switched on. Without this line in the log it is silent, whoever walks. */
void BackgroundSteps::log_first_report(uint32_t total)
{
    if (!until_first_report_) return;
    char line[80];
    snprintf(line, sizeof(line), "steps: the first report came after %u ms, total %u",
             unsigned(until_first_report_->elapsed(parts_.clock())), unsigned(total));
    lifecycle_log(line);
    until_first_report_.reset();
}

void BackgroundSteps::steps_reported(const StepReport &report)
{
    log_first_report(report.total);
    const uint32_t steps = chip_total_.new_steps(report.total);
    if (steps == 0) return;
    if (!is_reading_queue_) days_.clock_shows(parts_.time_of_day());
    days_.walked(steps, report.seconds_ago);
}

void BackgroundSteps::watch_was_asleep()
{
    queue_waits_ = true;
    since_failed_read_.reset();
}

void BackgroundSteps::read_queue_if_due()
{
    if (!queue_waits_) return;
    const uint32_t pause_ms = failed_reads_ < QUICK_READS ? READ_AGAIN_MS : TRY_AGAIN_MS;
    if (since_failed_read_ && since_failed_read_->elapsed(parts_.clock()) < pause_ms) return;
    read_queue();
}

/* A night can leave hundreds of reports: the clock, which is on the same bus, is read once for all of them. */
void BackgroundSteps::read_queue()
{
    if (!parts_.part.is_ready()) {
        queue_waits_ = false;               /* nothing waits in a sensor that is not prepared */
        return;
    }
    if (is_counting_) days_.clock_shows(parts_.time_of_day());
    is_reading_queue_ = true;
    const bool is_read = parts_.part.read_queue();
    is_reading_queue_ = false;
    queue_waits_ = !is_read;
    if (is_read) {
        failed_reads_ = 0;
        return;
    }
    since_failed_read_.emplace().start(parts_.clock());
    if (failed_reads_ == QUICK_READS) return;
    if (++failed_reads_ == QUICK_READS) lifecycle_log("steps: the sensor's queue cannot be read");
}

void BackgroundSteps::poll()
{
    read_queue_if_due();
    count_if_possible();
    save_from_time_to_time();
}

bool BackgroundSteps::is_worth_saving() const
{
    const DayOfSteps *const now = days_.kept().today(), *const saved = saved_.today();
    if (!now) return false;
    if (!saved || saved->day != now->day) return true;
    return now->steps >= saved->steps + SAVE_AFTER_STEPS;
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
    if (queue_waits_) read_queue();
    if (days_.has_undated()) days_.clock_shows(parts_.time_of_day());
    return write() && !queue_waits_ && !days_.has_undated();
}

bool BackgroundSteps::write()
{
    const KeptDays &now = days_.kept();
    if (now == saved_) return true;
    if (!parts_.store.save_days(now)) return false;
    saved_ = now;
    return true;
}
