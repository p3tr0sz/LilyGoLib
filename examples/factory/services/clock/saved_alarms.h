/**
 * @file  saved_alarms.h
 * @brief The alarms of the watch (clock.h): which are due, when the next one is, and which were missed.
 *
 * A look compares the minute with that of the last look, by year, month and day, and rings what lies between them: the
 * clock may have jumped, or the watch slept or restarted. When it was set back, the minutes that come again ring again: a
 * missing alarm is worse than a second one. Only a small correction does not repeat a ring. What each alarm remembers for
 * this, in settings.json too, is in alarm_slot.h.
 *
 * When the file cannot be written, an alarm that comes while the watch runs still rings. One from before the start does
 * not: it could ring, crash the watch, and ring again. It is told as missed instead, if it rings once, and told again after
 * each restart until the file can be written. If the watch restarts within the ten minutes after a ring that was not saved,
 * the alarm rings a second time as soon as the file can be written again, and not at all until then.
 *
 * A notice that waits for an open message is lost when the alarm rings the next day and the watch restarts after that.
 */
#pragma once

#include "alarm_slot.h"
#include "known_time.h"
#include "missed_alarms.h"
#include "snooze_countdown.h"

#include <array>

class SavedAlarms final : public Alarms {
public:
    SavedAlarms(AlarmStore &store, KnownTime &time, LongClock &clock, SnoozeCountdown &snooze)
        : time_(time), clock_(clock), snooze_(snooze),
          slots_{ { { store, 0 }, { store, 1 }, { store, 2 }, { store, 3 } } }
    {
        static_assert(SLOTS == 4, "each has its number above");
    }

    std::optional<Alarm> read(size_t slot) const override;
    bool write(size_t slot, const Alarm &alarm) override;
    bool remove(size_t slot) override;
    std::optional<uint32_t> rings_in_s(size_t slot) override;
    std::optional<Snooze> snoozed() const override { return snooze_.running(); }
    void cancel_snooze() override { snooze_.cancel(); }

    void follow_the_clock();                    /* while something rings, too, so that the file is right after a restart */
    /* The earliest one due; those of the same minute are over with it, and "once" is switched off. */
    std::optional<RungAlarm> take_due();
    uint32_t next_wake_ms();                    /* as Ringing::next_wake_ms() */
    void person_set_the_time_of_day();

    std::optional<MissedAlarm> missed() const;              /* these as in Ringing */
    void missed_was_told();
    std::optional<size_t> untrue_notice() const { return missed_.untrue_notice(); }
    void untrue_notice_was_taken_back();

private:
    bool needs_the_time() const;
    bool read_time();                           /* to last_look_, and follows a clock that was set. false: not known yet */
    void remember_look(LocalSecond second);
    static bool has_jumped_forward(const ClockLook &last, const ClockLook &look);
    void clock_went_back(const ClockLook &look);

    std::optional<LocalMinute> earliest_ring(LocalMinute now) const;
    void find_missed(LocalMinute now);
    std::optional<RungAlarm> ring(LocalMinute at, LocalMinute now);
    RingsAgain rings_again(const MissedAlarms::Missed &missed) const;

    KnownTime &time_;
    LongClock &clock_;
    SnoozeCountdown &snooze_;
    std::array<AlarmSlot, SLOTS> slots_;
    std::optional<ClockLook> last_look_;
    bool may_be_due_ = false;                   /* since the last look; it waits while something rings */
    LocalMinute known_since_ = 0;               /* the first look at a known time; what is later comes while the watch runs */
    MissedAlarms missed_;
};
