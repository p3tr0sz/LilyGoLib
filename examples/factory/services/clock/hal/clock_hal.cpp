/**
 * @file  clock_hal.cpp
 * @brief The one clock service, on the RTC and settings.json, which hal_interface.cpp reads and writes.
 */
#include "../saved_minute.h"
#include "../whole_clock.h"

#include "hal_interface.h"

#include <new>

static_assert(Alarms::SLOTS == WATCH_ALARM_COUNT && Countdowns::MOST_RECENT == WATCH_TIMER_RECENT_COUNT &&
              Countdown::LONGEST_S == WATCH_TIMER_MAX_SECONDS, "settings.json keeps as many as clock.h says");

namespace {

class Rtc final : public TimeOfDay {
public:
    /* The driver does not say when a reading failed: it gives whatever was there, the same twice perhaps. */
    std::optional<LocalTime> read() override
    {
        if (!hw_rtc_answers()) return std::nullopt;
        struct tm now;
        hw_get_date_time(now);
        return LocalTime{ now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_hour, now.tm_min, now.tm_sec };
    }
};

/* What did not change is not written again, unless the last writing failed. */
class SettingsFile final : public AlarmStore, public RecentLengthStore {
public:
    std::optional<Alarm> alarm(size_t slot) override
    {
        const watch_alarm_t saved = hw_get_watch_alarm(static_cast<uint8_t>(slot));
        if (!saved.used) return std::nullopt;
        return Alarm{ saved.hour, saved.minute, saved.days, saved.enabled };
    }

    std::optional<LocalMinute> counts_after(size_t slot) override
    {
        const watch_alarm_t saved = hw_get_watch_alarm(static_cast<uint8_t>(slot));
        if (!saved.used || !saved.counts_after) return std::nullopt;
        return saved.counts_after;
    }

    bool save_alarm(size_t slot, const std::optional<Alarm> &alarm, std::optional<LocalMinute> counts_after) override
    {
        watch_alarm_t next = { false, false, 0, 0, 0, 0 };
        if (alarm) next = { true, alarm->is_on, alarm->hour, alarm->minute, alarm->days, counts_after.value_or(0) };
        if (!is_behind_ && is_same(hw_get_watch_alarm(static_cast<uint8_t>(slot)), next)) return true;
        return write([&] { return hw_set_watch_alarm(static_cast<uint8_t>(slot), next); });
    }

    uint32_t recent_length_s(size_t index) override { return hw_get_watch_timer_recent(static_cast<uint8_t>(index)); }

    bool add_recent_length(uint32_t seconds) override
    {
        if (!is_behind_ && hw_get_watch_timer_recent(0) == seconds) return true;
        return write([&] { return hw_add_watch_timer_recent(seconds); });
    }

private:
    static bool is_same(const watch_alarm_t &a, const watch_alarm_t &b)
    {
        return a.used == b.used && (!a.used || (a.enabled == b.enabled && a.hour == b.hour && a.minute == b.minute &&
                                                a.days == b.days && a.counts_after == b.counts_after));
    }

    /* Without memory for the text of the file nothing is written, and the old file stays. */
    template <typename Write> bool write(Write write_file)
    {
        try {
            is_behind_ = !write_file();
        } catch (const std::bad_alloc &) {
            is_behind_ = true;
        }
        return !is_behind_;
    }

    bool is_behind_ = false;            /* the file does not hold what the memory does */
};

WholeClock &whole_clock()
{
    static Rtc rtc;
    static SettingsFile file;
    static WholeClock clock(milliseconds_since_start, rtc, file);
    return clock;
}

}   // namespace

const ClockService &clock_service()
{
    return whole_clock().service;
}

std::optional<int64_t> time_of_day_now()
{
    const std::optional<LocalSecond> now = whole_clock().time.read();
    return now && is_known(minute_of(*now)) ? now : std::nullopt;
}

void time_of_day_was_set()
{
    whole_clock().time.look_again_soon();
}

void person_set_the_time_of_day()
{
    whole_clock().alarms.person_set_the_time_of_day();
}
