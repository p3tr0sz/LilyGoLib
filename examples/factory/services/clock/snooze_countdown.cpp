#include "snooze_countdown.h"

void SnoozeCountdown::start(const RungAlarm &alarm)
{
    alarm_ = alarm;
    due_at_ms_ = clock_.now_ms() + Ringing::SNOOZE_MIN * 60 * 1000;
}

uint32_t SnoozeCountdown::left_ms() const
{
    const uint64_t now_ms = clock_.now_ms();
    return now_ms < due_at_ms_ ? static_cast<uint32_t>(due_at_ms_ - now_ms) : 0;
}

std::optional<Snooze> SnoozeCountdown::running() const
{
    if (!alarm_) return std::nullopt;
    return Snooze{ alarm_->slot, alarm_->hour, alarm_->minute, left_ms() };
}

std::optional<RungAlarm> SnoozeCountdown::take_due()
{
    if (!alarm_ || left_ms() > 0) return std::nullopt;
    const std::optional<RungAlarm> due = alarm_;
    alarm_.reset();
    return due;
}

uint32_t SnoozeCountdown::next_wake_ms() const
{
    return alarm_ ? left_ms() + 1 : 0;
}
