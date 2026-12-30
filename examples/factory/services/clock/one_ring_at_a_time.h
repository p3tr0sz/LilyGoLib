/**
 * @file  one_ring_at_a_time.h
 * @brief What rings now (clock.h). While something rings nothing else begins: what is due stays due and waits.
 */
#pragma once

#include "saved_alarms.h"
#include "several_countdowns.h"
#include "snooze_countdown.h"

class OneRingAtATime final : public Ringing {
public:
    OneRingAtATime(LongClock &clock, SeveralCountdowns &countdowns, SnoozeCountdown &snooze, SavedAlarms &alarms)
        : clock_(clock), countdowns_(countdowns), snooze_(snooze), alarms_(alarms) {}

    std::optional<Ring> tick() override;
    void stop() override { ring_.reset(); }
    bool snooze() override;

    std::optional<Ring> unanswered() const override;
    void unanswered_was_told() override;

    std::optional<MissedAlarm> missed() const override { return alarms_.missed(); }
    void missed_was_told() override { alarms_.missed_was_told(); }
    std::optional<size_t> untrue_notice() const override { return alarms_.untrue_notice(); }
    void untrue_notice_was_taken_back() override { alarms_.untrue_notice_was_taken_back(); }

    uint32_t next_wake_ms() override;

private:
    void begin_what_is_due();
    void begin(const RungAlarm &alarm);
    void remember_unanswered();

    LongClock &clock_;
    SeveralCountdowns &countdowns_;
    SnoozeCountdown &snooze_;
    SavedAlarms &alarms_;

    std::optional<Ring> ring_;
    size_t slot_ = 0;                       /* of the alarm that rings */
    uint64_t rings_until_ms_ = 0;

    std::array<Ring, 8> unanswered_{};      /* oldest first */
    size_t unanswered_count_ = 0;
};
