/**
 * @file  alarm_slot.h
 * @brief One alarm of the watch and the minute after which it counts, in settings.json and in memory: when it rings next,
 *        also after a restart or when the clock was set. What is due and told of all of them: saved_alarms.h.
 *
 * settings.json has that minute with each alarm that is on. It is written with the alarm and before it rings, and
 * otherwise only when the alarm would ring at another time with it, or when it is ahead of the clock and so counts as
 * missing. While the clock is not set (is_known()) it stays as it is.
 *
 * Which of the two is wrong then nobody knows, and a silent alarm is worse than a second one. So if it is the clock, which
 * was behind at the start, an alarm may ring or be told a second time once Network Time sets it right. One stays silent
 * only if the clock then jumps over it to that minute, or a long sleep was so inexact that it looks like a jump.
 *
 * An alarm that is off has a minute there only if it rings once and rang late, for a minute from before the start. If that
 * clock was ahead, the minute is still to come when Network Time sets it, also after more restarts, and the alarm comes on
 * again. Not at a first look: a clock that is behind then would repeat a ring that was right. If the clock was right at the
 * ring and wrong only for a while after it, the alarm stays on and rings once more the next day.
 */
#pragma once

#include "alarm_rule.h"
#include "clock_store.h"

/* What the clock said, and when. */
struct ClockLook {
    LocalSecond second;
    uint64_t at_ms;

    LocalMinute minute() const { return minute_of(second); }
};

class AlarmSlot {
public:
    /* No second ring for the same minute when it comes again this soon after the ring began, whatever the clock says. */
    static constexpr int64_t SAME_RING_MS = 2 * 60 * 1000;

    AlarmSlot(AlarmStore &store, size_t slot) : store_(store), slot_(slot) {}

    std::optional<Alarm> read() const;
    bool write(const Alarm &alarm, const std::optional<ClockLook> &now);
    bool remove() { return store_.save_alarm(slot_, std::nullopt, std::nullopt); }
    bool is_on() const;

    void first_look(LocalMinute now);               /* at a time that is not known, too */
    void clock_became_known(LocalMinute now);
    void clock_went_back(const ClockLook &now, bool was_wrong_since_the_start);
    void clock_jumped_forward(const ClockLook &now);
    void person_set_the_clock(const ClockLook &now);
    void save_if_it_matters();

    /* A "Once" alarm that rang late and may have to come on again. */
    bool rang_late() const { return late_ring().has_value(); }
    void come_on_again_if_too_early(const ClockLook &now);

    std::optional<LocalMinute> next_ring_at(LocalMinute now) const;     /* overdue, now or to come */
    /* "Once" only: the last minute that is over by more than MOST_LATE_MIN, if it is not due now. It is over then. */
    std::optional<LocalMinute> take_missed(LocalMinute now);

    enum class Due : uint8_t { InItsMinute, BeforeTheStart };
    /* Saves the ring before it begins, so the file decides after a crash. false: one from before the start could not be
     * saved. It must not ring, or a watch that crashes would ring again and again. */
    bool begin_ring(LocalMinute at, Due due, uint64_t now_ms);
    void is_over_until(LocalMinute at);

private:
    struct LastRing {
        LocalMinute minute;
        uint64_t began_at_ms;
    };

    std::optional<LocalMinute> late_ring() const;
    bool is_same_ring(const ClockLook &now) const;
    LocalMinute after_repeated_ring(LocalMinute counts_after, const ClockLook &now) const;

    AlarmStore &store_;
    const size_t slot_;
    std::optional<LocalMinute> counts_after_;       /* rings in later minutes only; nothing: not looked yet */
    std::optional<LastRing> last_ring_;
    /* The last minute it surely needs not ring in: from the file, or its last ring. Counts when the clock turns out to have
     * been wrong since the start, ahead or behind. */
    std::optional<LocalMinute> settled_until_;
};
