/**
 * @file  clock.h
 * @brief What counts and rings while no app is open: the stopwatch, the timers, the alarms, and what rings now.
 *
 * UI thread only, except time_of_day_was_set(). No other thread asks today: no web route reads alarms or timers, and
 * POST /api/time sets the clock on the UI thread.
 *
 * Stopwatch, timers and snooze count milliseconds since the start of the watch, so setting the clock does not move them,
 * and a restart ends them. Alarms go by the time of day; they and the recent lengths of the timers are in settings.json.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

enum class LapResult : uint8_t { Added, Full, NotRunning };

class LapStopwatch {
public:
    static constexpr size_t MOST_LAPS = 30;

    virtual void start() = 0;           /* goes on from where it was paused; nothing while it runs */
    virtual void pause() = 0;           /* nothing while it stands */
    virtual void reset() = 0;           /* stands at zero without laps, also when it was running */
    virtual LapResult lap() = 0;        /* anything but Added changes nothing */

    virtual bool is_running() const = 0;
    virtual uint64_t elapsed_ms() const = 0;
    virtual size_t lap_count() const = 0;
    /* The time on the stopwatch when lap `index` was taken, 0 being the first; 0 for one that does not exist. */
    virtual uint64_t elapsed_at_lap_ms(size_t index) const = 0;

protected:
    ~LapStopwatch() = default;
};

enum class CountdownState : uint8_t { Idle, Running, Paused };

class Countdown {
public:
    static constexpr uint32_t LONGEST_S = 24 * 60 * 60 - 1;

    virtual bool start(uint32_t seconds) = 0;   /* in place of one that runs. false, and nothing changes: 0 or too long */
    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual void cancel() = 0;                  /* each of the three does nothing in a state it does not fit */

    /* Idle from the moment it rings. While something else rings it waits as Running with nothing left. */
    virtual CountdownState state() const = 0;
    virtual uint32_t left_ms() const = 0;       /* 0 when idle */
    virtual uint32_t length_s() const = 0;      /* of the last one started; 0 before the first */

protected:
    ~Countdown() = default;
};

/* The timers of the watch, which know nothing of each other. */
class Countdowns {
public:
    static constexpr size_t SLOTS = 5;
    static constexpr size_t MOST_RECENT = 3;

    virtual Countdown &at(size_t slot) = 0;                     /* below SLOTS */
    virtual const Countdown &at(size_t slot) const = 0;

    /* Lengths a person chose, newest first; 0: no more. Remembering one that is there moves it to the front. false: it
     * was not saved, or is 0 or too long. */
    virtual uint32_t recent_length_s(size_t index) const = 0;
    virtual bool remember_length(uint32_t seconds) = 0;

protected:
    ~Countdowns() = default;
};

/* Rings at the start of its minute, or up to a second later: the RTC tells whole seconds. */
struct Alarm {
    uint8_t hour = 7;
    uint8_t minute = 0;
    uint8_t days = 0;           /* bit 0 is Sunday; 0: rings once and is switched off then */
    bool is_on = true;
};

/* The one of the watch: a second one takes its place. It rings with the time of its alarm, and goes on when that alarm
 * is changed, switched off or deleted. Whoever wants that otherwise cancels it. */
struct Snooze {
    size_t slot;                /* of the alarm it came from */
    uint8_t hour, minute;       /* that alarm's time when it rang */
    uint32_t left_ms;
};

class Alarms {
public:
    static constexpr size_t SLOTS = 4;
    /* One whose minute was missed, asleep, during a restart or by a jump of the clock, still rings this much later, unless
     * a person set the clock. When the clock goes back and a minute comes again, its alarm rings again, but not within two
     * minutes of the first ring. One that rings once and was missed by more leaves a notice (Ringing::missed()), stays on
     * and rings the next day. */
    static constexpr int MOST_LATE_MIN = 10;

    virtual std::optional<Alarm> read(size_t slot) const = 0;       /* nothing: the slot is free, or was damaged */
    /* The alarm counts from now on: written in its own minute, it rings the next day. false: not saved, so it holds only
     * until the next restart; for a slot or a time that does not exist nothing changed. */
    virtual bool write(size_t slot, const Alarm &alarm) = 0;
    virtual bool remove(size_t slot) = 0;

    /* Nothing: the slot is free or its alarm off, or the time of day is not known. */
    virtual std::optional<uint32_t> rings_in_s(size_t slot) = 0;

    virtual std::optional<Snooze> snoozed() const = 0;
    virtual void cancel_snooze() = 0;

protected:
    ~Alarms() = default;
};

enum class RingKind : uint8_t { Timer, Alarm };

struct Ring {
    RingKind kind;
    uint8_t hour, minute;       /* Alarm: the time it was set to, also after a snooze */
    uint32_t length_s;          /* Timer: what it was started with */
};

enum class RingsAgain : uint8_t { No, Today, Tomorrow };       /* No: it was switched off, changed or deleted since */

/* One that rings once and did not, because the watch slept, was off, or its clock jumped by more than MOST_LATE_MIN. */
struct MissedAlarm {
    size_t slot;                /* its notice takes the place of an earlier one of this slot */
    uint8_t hour, minute;
    int days_ago;               /* 0: today. Seen from the moment it is asked, as rings_again */
    uint8_t weekday;            /* of the day it was missed on; 0 is Sunday */
    RingsAgain rings_again;
};

/* For the shell, which shows the ring page. One rings at a time. What becomes due meanwhile waits: first the timers, then
 * a snooze, then the alarms, of each the earliest first. Alarms of the same minute ring as one. */
class Ringing {
public:
    static constexpr uint32_t ANSWER_WITHIN_MS = 60 * 1000;
    static constexpr uint32_t SNOOZE_MIN = 9;

    /* Ask every 250 ms. What rings now, the same until it is answered or its time is over. Between two that nobody
     * answers it says "nothing" once. */
    virtual std::optional<Ring> tick() = 0;
    virtual void stop() = 0;
    virtual bool snooze() = 0;                  /* false, and nothing changes: no alarm rings */

    /* The oldest one that nobody answered in time and no notice told of yet. Only the last few are kept. */
    virtual std::optional<Ring> unanswered() const = 0;
    virtual void unanswered_was_told() = 0;

    /* The oldest one no notice told of yet; of several days the last one, and of alarms of the same minute one. It is
     * there again after a restart until it was told. */
    virtual std::optional<MissedAlarm> missed() const = 0;
    virtual void missed_was_told() = 0;
    /* The slot whose notice was told by a clock that was wrong: that minute is still to come, or the alarm rang. */
    virtual std::optional<size_t> untrue_notice() const = 0;
    virtual void untrue_notice_was_taken_back() = 0;

    /* For light sleep: until something can ring, 1 when it can already, 0 when nothing is to come. What rings now does
     * not count: a person who switches the display off meanwhile wants quiet. */
    virtual uint32_t next_wake_ms() = 0;

protected:
    ~Ringing() = default;
};

struct ClockService {
    LapStopwatch &stopwatch;
    Countdowns &countdowns;
    Alarms &alarms;
    Ringing &ringing;
};

const ClockService &clock_service();

/* The time a person reads on the watch, in seconds since the beginning of 1970, without a time zone. Nothing: the watch does
 * not know the time yet, so its clock stands before 2024. Reads the RTC. */
std::optional<int64_t> time_of_day_now();

/* Whoever sets the time of day says so afterwards, from any task. Without it the alarms notice within a minute, as the
 * RTC is read once a minute. */
void time_of_day_was_set();

/* Besides, when a person set it by hand, on this watch: then no alarm rings late, only one of the very minute it was set
 * to. Not for Network Time, GPS or the desktop. */
void person_set_the_time_of_day();
