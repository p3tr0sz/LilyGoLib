/**
 * @file  fake_clock_parts.h
 * @brief A watch whose time passes when the test says so: milliseconds, an RTC that goes on with them, and a store that
 *        may refuse to write.
 */
#pragma once

#include "services/clock/whole_clock.h"

#include <functional>
#include <utility>

inline uint32_t &fake_ms()
{
    static uint32_t ms = 0;
    return ms;
}

inline uint32_t read_fake_ms() { return fake_ms(); }

/* From day to day within the year: written differently from what it checks. */
inline LocalTime local_time_at(LocalSecond second)
{
    LocalTime time = { 1970, 1, 1, 0, 0, 0 };
    LocalSecond days = second / 86400;
    for (int length = 365; days >= length; length = is_real({ time.year, 2, 29, 0, 0, 0 }) ? 366 : 365) {
        days -= length;
        time.year++;
    }
    for (; days > 0; days--) {
        const LocalTime day = time;
        time.day++;
        if (is_real(time)) continue;
        time = { day.year, day.month + 1, 1, 0, 0, 0 };
        if (!is_real(time)) time = { day.year + 1, 1, 1, 0, 0, 0 };
    }
    time.hour = static_cast<int>(second % 86400 / 3600);
    time.minute = static_cast<int>(second % 3600 / 60);
    time.second = static_cast<int>(second % 60);
    return time;
}

class FakeRtc final : public TimeOfDay {
public:
    std::optional<LocalTime> read() override
    {
        readings++;
        const std::optional<LocalTime> answer = answer_now();
        if (during_reading) std::exchange(during_reading, nullptr)();
        return answer;
    }

    std::optional<LocalTime> answer_now()
    {
        if (gives_once) return std::exchange(gives_once, std::nullopt);
        if (gives_instead) return *gives_instead;
        if (!is_readable) return std::nullopt;
        return local_time_at(now());
    }

    LocalSecond now() const { return (set_to_ms_ + uint32_t(fake_ms() - set_at_ms_)) / 1000; }
    void set(const LocalTime &time)
    {
        set_to_ms_ = second_of(time) * 1000;
        set_at_ms_ = fake_ms();
    }
    void run_ahead_by(int64_t milliseconds) { set_to_ms_ += milliseconds; }

    bool is_readable = true;
    std::optional<LocalTime> gives_instead;
    std::optional<LocalTime> gives_once;        /* the next reading only */
    std::function<void()> during_reading;       /* once, when the answer is fixed and not given yet */
    int readings = 0;

private:
    int64_t set_to_ms_ = 0;
    uint32_t set_at_ms_ = 0;
};

class FakeClockStore final : public AlarmStore, public RecentLengthStore {
public:
    std::optional<Alarm> alarm(size_t slot) override { return alarms[slot]; }
    std::optional<LocalMinute> counts_after(size_t slot) override { return minutes[slot]; }
    bool save_alarm(size_t slot, const std::optional<Alarm> &alarm, std::optional<LocalMinute> counts_after) override
    {
        const bool is_saved = is_writable && refuses_next == 0;
        if (refuses_next > 0) refuses_next--;
        if (is_saved) file_.reset();
        else if (!file_) file_ = File{ alarms, minutes };
        alarms[slot] = alarm;
        minutes[slot] = counts_after;
        writes++;
        return is_saved;
    }
    /* What could not be written is lost then. */
    void restart()
    {
        if (!file_) return;
        alarms = file_->alarms;
        minutes = file_->minutes;
        file_.reset();
    }
    uint32_t recent_length_s(size_t index) override { return lengths[index]; }
    bool add_recent_length(uint32_t seconds) override
    {
        lengths = { seconds, lengths[0], lengths[1] };
        return is_writable;
    }

    typedef std::array<std::optional<Alarm>, Alarms::SLOTS> SavedAlarmList;
    typedef std::array<std::optional<LocalMinute>, Alarms::SLOTS> SavedMinutes;

    SavedAlarmList alarms;
    SavedMinutes minutes;           /* counts_after() */
    std::array<uint32_t, Countdowns::MOST_RECENT> lengths{};
    bool is_writable = true;
    int refuses_next = 0;           /* so many writings */
    int writes = 0;

private:
    struct File {
        SavedAlarmList alarms;
        SavedMinutes minutes;
    };
    std::optional<File> file_;      /* only while it holds something else than the memory */
};

/* 26 December 2026 is a Saturday. */
constexpr LocalTime SATURDAY_7_00 = { 2026, 12, 26, 7, 0, 0 };
constexpr uint8_t SUNDAYS = 1 << 0, MONDAYS = 1 << 1, SATURDAYS = 1 << 6;
constexpr uint32_t A_MINUTE = 60 * 1000;
constexpr uint32_t A_MINUTE_OR_SO = A_MINUTE + 1000;     /* the RTC tells whole seconds: an alarm may ring that late */
constexpr uint32_t AN_HOUR = 60 * A_MINUTE;

struct WatchWithAClock {
    explicit WatchWithAClock(const LocalTime &time = SATURDAY_7_00, uint32_t milliseconds = 5000)
    {
        fake_ms() = milliseconds;
        rtc.set(time);
        clock.emplace(read_fake_ms, rtc, store);
        ringing().tick();
    }

    Alarms &alarms() { return clock->alarms; }
    Ringing &ringing() { return clock->ringing; }
    Countdown &countdown(size_t slot = 0) { return clock->countdowns.at(slot); }

    void restart()
    {
        stop();
        start();
    }
    void stop() { clock.reset(); }
    void start()
    {
        store.restart();
        clock.emplace(read_fake_ms, rtc, store);
        ringing().tick();                   /* one reading of a clock not known yet does not count */
    }

    /* Awake: the shell asks every 250 ms. Ends early when something rings; true then. */
    bool rings_within(uint32_t milliseconds)
    {
        for (uint32_t passed = 0; passed < milliseconds; passed += 250) {
            fake_ms() += 250;
            if (ringing().tick()) return true;
        }
        return false;
    }

    /* Asleep, or off after stop(): nobody asks. */
    void sleep(uint32_t milliseconds) { fake_ms() += milliseconds; }
    void restart_after(uint32_t milliseconds)
    {
        stop();
        sleep(milliseconds);
        start();
    }
    bool rings() { return ringing().tick().has_value(); }

    int hour_and_minute()       /* 730 for 07:30, -1: no alarm rings */
    {
        const std::optional<Ring> ring = ringing().tick();
        return ring && ring->kind == RingKind::Alarm ? ring->hour * 100 + ring->minute : -1;
    }

    void network_sets(const LocalTime &time)
    {
        rtc.set(time);
        clock->time.look_again_soon();
    }
    void person_sets(const LocalTime &time)
    {
        network_sets(time);
        clock->alarms.person_set_the_time_of_day();
    }

    FakeRtc rtc;
    FakeClockStore store;
    std::optional<WholeClock> clock;
};

inline Alarm once(uint8_t hour, uint8_t minute) { return { hour, minute, 0, true }; }
inline Alarm on_days(uint8_t days, uint8_t hour, uint8_t minute) { return { hour, minute, days, true }; }
