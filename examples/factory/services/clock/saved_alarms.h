/**
 * @file  saved_alarms.h
 * @brief The alarms of the watch (clock.h): which are due, and when the next one is.
 *
 * A look compares the minute with that of the last look, by year, month and day, and rings what lies between them: the
 * clock may have jumped, or the watch slept. When it was set back, the minutes that come again ring again: a missing
 * alarm is worse than a second one. Only a small correction does not repeat a ring (SAME_RING_MS).
 */
#pragma once

#include "alarm_rule.h"
#include "clock_store.h"
#include "known_time.h"
#include "snooze_countdown.h"

#include <array>

class SavedAlarms final : public Alarms {
public:
    /* No second ring for the same minute when it comes again this soon after the ring began, whatever the clock says. */
    static constexpr int64_t SAME_RING_MS = 2 * 60 * 1000;

    SavedAlarms(AlarmStore &store, KnownTime &time, LongClock &clock, SnoozeCountdown &snooze)
        : store_(store), time_(time), clock_(clock), snooze_(snooze) {}

    std::optional<Alarm> read(size_t slot) const override;
    bool write(size_t slot, const Alarm &alarm) override;
    bool remove(size_t slot) override;
    std::optional<uint32_t> rings_in_s(size_t slot) override;
    std::optional<Snooze> snoozed() const override { return snooze_.running(); }
    void cancel_snooze() override { snooze_.cancel(); }

    /* The earliest one due; those of the same minute are over with it, and "once" is switched off. */
    std::optional<RungAlarm> take_due();
    uint32_t next_wake_ms();                    /* as Ringing::next_wake_ms() */
    void person_set_the_time_of_day();

private:
    struct LastRing {
        LocalMinute minute;
        uint64_t began_at_ms;
    };

    bool is_any_on() const;
    std::optional<LocalSecond> read_time();     /* and follows a clock that was set back */
    void remember_look(LocalMinute now);
    std::optional<LocalMinute> ring_of(size_t slot, LocalSecond now) const;     /* overdue, now or to come */
    bool repeats_last_ring(size_t slot, LocalMinute at, LocalSecond now) const;
    std::optional<LocalMinute> earliest_ring(LocalSecond now) const;
    std::optional<RungAlarm> ring(LocalMinute at, LocalSecond now);

    AlarmStore &store_;
    KnownTime &time_;
    LongClock &clock_;
    SnoozeCountdown &snooze_;
    std::optional<LocalMinute> last_look_;
    std::array<std::optional<LocalMinute>, SLOTS> counts_after_;    /* rings in later minutes only; nothing: not looked yet */
    std::array<std::optional<LastRing>, SLOTS> last_ring_;
};
