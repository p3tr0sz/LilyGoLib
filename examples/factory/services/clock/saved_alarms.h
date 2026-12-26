/**
 * @file  saved_alarms.h
 * @brief The alarms of the watch (clock.h): which are due, and when the next one is.
 *
 * A look compares the minute with that of the last look, by year, month and day, and rings what lies between them: the
 * clock may have jumped, or the watch slept. When it was set back, the minutes that come again ring again.
 */
#pragma once

#include "alarm_rule.h"
#include "clock_store.h"
#include "known_time.h"
#include "snooze_countdown.h"

#include <array>

class SavedAlarms final : public Alarms {
public:
    SavedAlarms(AlarmStore &store, KnownTime &time, SnoozeCountdown &snooze) : store_(store), time_(time), snooze_(snooze) {}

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
    bool is_any_on() const;
    std::optional<LocalSecond> read_time();     /* and follows a clock that was set back */
    void remember_look(LocalMinute now);
    std::optional<LocalMinute> ring_of(size_t slot, LocalMinute now) const;     /* overdue, now or to come */
    std::optional<LocalMinute> earliest_ring(LocalMinute now) const;
    std::optional<RungAlarm> ring(LocalMinute at, LocalMinute now);

    AlarmStore &store_;
    KnownTime &time_;
    SnoozeCountdown &snooze_;
    std::optional<LocalMinute> last_look_;
    std::array<std::optional<LocalMinute>, SLOTS> counts_after_;    /* rings in later minutes only; nothing: not looked yet */
};
