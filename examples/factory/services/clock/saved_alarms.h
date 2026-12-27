/**
 * @file  saved_alarms.h
 * @brief The alarms of the watch (clock.h): which are due, and when the next one is.
 *
 * A look compares the minute with that of the last look, by year, month and day, and rings what lies between them: the
 * clock may have jumped, or the watch slept. When it was set back, the minutes that come again ring again: a missing
 * alarm is worse than a second one. Only a small correction does not repeat a ring (SAME_RING_MS).
 *
 * settings.json has the minute after which each alarm counts, so a look after a restart compares with that. It is written
 * with the alarm and before it rings, and otherwise only when the alarm would ring at another time with it. While the
 * clock is not set (is_known()) it stays as it is, and alarms ring from the start of the watch on.
 *
 * When the file cannot be written, an alarm that comes while the watch runs still rings. One from before the start does
 * not: it could ring, crash the watch, and ring again. If the watch restarts within the ten minutes after a ring that
 * was not saved, the alarm rings a second time as soon as the file can be written again, and not at all until then.
 */
#pragma once

#include "alarm_rule.h"
#include "clock_store.h"
#include "known_time.h"
#include "missed_alarms.h"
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

    std::optional<MissedAlarm> missed() const;              /* these as in Ringing */
    void missed_was_told();
    std::optional<size_t> untrue_notice() const { return missed_.untrue_notice(); }
    void untrue_notice_was_taken_back();

private:
    struct LastRing {
        LocalMinute minute;
        uint64_t began_at_ms;
    };

    bool is_any_on() const;
    std::optional<LocalSecond> read_time();     /* and follows a clock that was set */
    void remember_look(LocalSecond now);
    void clock_became_known(LocalMinute now);
    void clock_went_back(LocalSecond now);
    LocalMinute after_repeated_ring(const LastRing &last, LocalMinute counts_after, LocalSecond now) const;
    void save_if_it_matters(size_t slot);

    RingsAgain rings_again(const MissedAlarms::Missed &missed) const;
    void find_missed(LocalMinute now);
    std::optional<LocalMinute> ring_of(size_t slot, LocalMinute now) const;     /* overdue, now or to come */
    std::optional<LocalMinute> earliest_ring(LocalMinute now) const;
    std::optional<RungAlarm> ring(LocalMinute at, LocalMinute now);
    bool save_ring(size_t slot, LocalMinute at);

    AlarmStore &store_;
    KnownTime &time_;
    LongClock &clock_;
    SnoozeCountdown &snooze_;
    std::optional<LocalMinute> last_look_;
    std::array<std::optional<LocalMinute>, SLOTS> counts_after_;    /* rings in later minutes only; nothing: not looked yet */
    std::array<std::optional<LastRing>, SLOTS> last_ring_;
    MissedAlarms missed_;

    LocalMinute known_since_ = 0;               /* the first look at a known time; what is later comes while the watch runs */
    /* The last minute it surely needs not ring in: from the file, or its last ring. Counts again when the clock turns out
     * to have been wrong since the start. */
    std::array<std::optional<LocalMinute>, SLOTS> settled_until_;
};
