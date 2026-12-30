#include "one_ring_at_a_time.h"

#include <algorithm>

std::optional<Ring> OneRingAtATime::tick()
{
    const uint64_t now_ms = clock_.now_ms();        /* also when nothing counts: see long_clock.h */
    if (!ring_) {
        begin_what_is_due();
    } else if (now_ms >= rings_until_ms_) {
        remember_unanswered();
        ring_.reset();
    } else {
        alarms_.follow_the_clock();
    }
    return ring_;
}

void OneRingAtATime::begin_what_is_due()
{
    if (const std::optional<uint32_t> length_s = countdowns_.take_end()) {
        ring_ = Ring{ RingKind::Timer, 0, 0, *length_s };
        rings_until_ms_ = clock_.now_ms() + ANSWER_WITHIN_MS;
    } else if (const std::optional<RungAlarm> snoozed = snooze_.take_due()) {
        begin(*snoozed);
    } else if (const std::optional<RungAlarm> alarm = alarms_.take_due()) {
        begin(*alarm);
    }
}

void OneRingAtATime::begin(const RungAlarm &alarm)
{
    ring_ = Ring{ RingKind::Alarm, alarm.hour, alarm.minute, 0 };
    slot_ = alarm.slot;
    rings_until_ms_ = clock_.now_ms() + ANSWER_WITHIN_MS;
}

bool OneRingAtATime::snooze()
{
    if (!ring_ || ring_->kind != RingKind::Alarm) return false;
    snooze_.start({ slot_, ring_->hour, ring_->minute });
    ring_.reset();
    return true;
}

void OneRingAtATime::remember_unanswered()
{
    if (unanswered_count_ == unanswered_.size()) unanswered_was_told();     /* the oldest gives way */
    unanswered_[unanswered_count_++] = *ring_;
}

std::optional<Ring> OneRingAtATime::unanswered() const
{
    if (!unanswered_count_) return std::nullopt;
    return unanswered_.front();
}

void OneRingAtATime::unanswered_was_told()
{
    if (!unanswered_count_) return;
    std::rotate(unanswered_.begin(), unanswered_.begin() + 1, unanswered_.end());
    unanswered_count_--;
}

uint32_t OneRingAtATime::next_wake_ms()
{
    uint32_t next = 0;
    for (const uint32_t wake : { countdowns_.next_wake_ms(), snooze_.next_wake_ms(), alarms_.next_wake_ms() }) {
        if (wake && (!next || wake < next)) next = wake;
    }
    if (!ring_ || !next) return next;
    const uint64_t now_ms = clock_.now_ms();        /* what comes next can only ring after this one */
    return now_ms < rings_until_ms_ ? std::max(next, static_cast<uint32_t>(rings_until_ms_ - now_ms) + 1) : 1;
}
