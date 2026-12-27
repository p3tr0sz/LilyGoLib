#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  weeks_of_alarms_test.cpp
 * @brief Host test with random alarms and timers through many days, on a watch that sleeps most of the time and whose
 *        milliseconds do not go exactly with the RTC: every alarm rings, once, in order, and never early.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <random>
#include <vector>

namespace {

typedef std::array<Alarm, Alarms::SLOTS> AllAlarms;

struct Chance {
    std::mt19937 random{ 20261227 };

    uint32_t up_to(uint32_t most) { return static_cast<uint32_t>(random() % (most + 1)); }
    bool one_in(uint32_t many) { return up_to(many - 1) == 0; }
    /* Many in the same few minutes, so that some come together. */
    Alarm alarm()
    {
        const uint8_t days = one_in(4) ? uint8_t(0) : static_cast<uint8_t>(up_to(127));
        return { uint8_t(one_in(2) ? 7 : up_to(23)), uint8_t(up_to(5)), days, !one_in(5) };
    }
};

bool is_at(const Alarm &alarm, LocalMinute at)
{
    if (!alarm.is_on || alarm.hour * 60 + alarm.minute != at % MINUTES_A_DAY) return false;
    return !alarm.days || (alarm.days >> weekday_of(at) & 1);
}

/* Minute by minute: written differently from what it checks. */
std::vector<LocalMinute> minutes_that_ring(AllAlarms alarms, LocalMinute after, LocalMinute end)
{
    std::vector<LocalMinute> minutes;
    for (LocalMinute at = after + 1; at <= end; at++) {
        bool rings = false;
        for (Alarm &alarm : alarms) {
            if (!is_at(alarm, at)) continue;
            rings = true;
            if (!alarm.days) alarm.is_on = false;
        }
        if (rings) minutes.push_back(at);
    }
    return minutes;
}

/* As long as it is told to, while the RTC goes up to 0.3 % faster or slower. Never nine minutes or more apart: later than
 * ten an alarm is lost, by the rule. */
void sleep_until_the_wake_up(WatchWithAClock &watch, Chance &chance)
{
    const uint32_t wake = watch.ringing().next_wake_ms();
    EXPECT_TRUE(wake != 0);
    watch.sleep(wake);
    const int64_t off = int64_t(wake) * (int64_t(chance.up_to(60)) - 30) / 10000;
    watch.rtc.run_ahead_by(std::min<int64_t>(std::max<int64_t>(off, -9 * int64_t(A_MINUTE)), 9 * int64_t(A_MINUTE)));
}

/* Lets it ring for a while, and stops it three times out of four; else its time ends. */
void answer(WatchWithAClock &watch, Chance &chance)
{
    fake_ms() += chance.up_to(20) * 1000;
    if (!chance.one_in(4)) {
        watch.ringing().stop();
        return;
    }
    for (int second = 0; second <= 60 && watch.rings(); second++) fake_ms() += 1000;
}

void live_through_ten_days(Chance &chance)
{
    WatchWithAClock watch({ 2027, 12, 20, 6, 58, int(chance.up_to(59)) }, chance.random());
    AllAlarms alarms;
    for (size_t slot = 0; slot < alarms.size(); slot++) {
        alarms[slot] = chance.alarm();
        watch.alarms().write(slot, alarms[slot]);
    }
    const LocalMinute start = minute_of(watch.rtc.now()), end = start + 10 * MINUTES_A_DAY;
    const std::vector<LocalMinute> expected = minutes_that_ring(alarms, start, end);
    size_t rung = 0;
    while (rung < expected.size()) {
        if (const std::optional<Ring> ring = watch.ringing().tick()) {
            if (ring->kind == RingKind::Alarm) {
                const LocalMinute at = expected[rung++], now = minute_of(watch.rtc.now());
                EXPECT_EQ(ring->hour * 60 + ring->minute, at % MINUTES_A_DAY);
                EXPECT_TRUE(now >= at && now <= at + Alarms::MOST_LATE_MIN);
                if (now < at || now > at + Alarms::MOST_LATE_MIN) return;
            }
            answer(watch, chance);
            continue;
        }
        if (chance.one_in(6)) watch.countdown().start(1 + chance.up_to(4000));
        if (chance.one_in(2)) fake_ms() += 250;
        else sleep_until_the_wake_up(watch, chance);
    }
    while (minute_of(watch.rtc.now()) < end) {      /* and nothing more */
        const std::optional<Ring> ring = watch.ringing().tick();
        EXPECT_FALSE(ring && ring->kind == RingKind::Alarm);
        if (ring) watch.ringing().stop();
        fake_ms() += 20 * A_MINUTE;
    }
}

}   // namespace

TEST(every_alarm_rings_once_through_weeks_of_inexact_sleep)
{
    Chance chance;
    for (int round = 0; round < 60; round++) live_through_ten_days(chance);
}
#endif /* LIFECYCLE_HOST_TEST */
