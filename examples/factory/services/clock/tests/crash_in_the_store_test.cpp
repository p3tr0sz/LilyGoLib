#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  crash_in_the_store_test.cpp
 * @brief Host test with a watch that crashes in the middle of saving, before or after the file is written, besides random
 *        sleeps, restarts and small corrections of the clock. No minute rings twice, none that the watch was awake for within
 *        ten minutes stays silent unless the crash came after its ring was saved, and every alarm missed by more is told.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <cstdio>
#include <map>
#include <random>
#include <set>

namespace {

struct Crash {};

LocalMinute last_minute_of(const Alarm &alarm, LocalMinute now)
{
    return now - (now - alarm.hour * 60 - alarm.minute) % MINUTES_A_DAY;
}

struct CrashingStore final : public AlarmStore, public RecentLengthStore {
    explicit CrashingStore(FakeRtc &rtc) : rtc(rtc) {}

    FakeRtc &rtc;
    FakeClockStore file;
    int crash_before = -1, crash_after = -1;        /* so many writings from now; -1: none */
    std::set<LocalMinute> saved_and_crashed;

    std::optional<Alarm> alarm(size_t slot) override { return file.alarm(slot); }
    std::optional<LocalMinute> counts_after(size_t slot) override { return file.counts_after(slot); }
    bool save_alarm(size_t slot, const std::optional<Alarm> &alarm, std::optional<LocalMinute> counts_after) override
    {
        if (crash_before >= 0 && crash_before-- == 0) throw Crash{};
        const bool is_saved = file.save_alarm(slot, alarm, counts_after);
        if (crash_after >= 0 && crash_after-- == 0) {
            if (alarm) saved_and_crashed.insert(last_minute_of(*alarm, minute_of(rtc.now())));
            throw Crash{};
        }
        return is_saved;
    }
    uint32_t recent_length_s(size_t) override { return 0; }
    bool add_recent_length(uint32_t) override { return true; }
};

struct Life {
    explicit Life(uint32_t seed) : random(seed)
    {
        fake_ms() = seed * 1000003u;
        rtc.set({ 2026, 12, 26, 6, 40, 20 });
        clock.emplace(read_fake_ms, rtc, store);
        for (size_t slot = 0; slot < Alarms::SLOTS; slot++) write(slot);
    }

    int any(int from, int to) { return std::uniform_int_distribution<int>(from, to)(random); }
    LocalMinute now() const { return minute_of(rtc.now()); }

    void write(size_t slot)
    {
        alarms[slot] = { uint8_t(any(6, 8)), uint8_t(any(0, 11) * 5), uint8_t(any(0, 1) ? 0 : any(1, 127)), true };
        clock->alarms.write(slot, alarms[slot]);
        written[slot] = now();
    }

    void restart()
    {
        clock.reset();
        store.crash_before = store.crash_after = -1;
        clock.emplace(read_fake_ms, rtc, store);
    }

    void tick()
    {
        try {
            if (const std::optional<Ring> ring = clock->ringing.tick()) {
                const LocalMinute today = now() - now() % MINUTES_A_DAY, at = today + ring->hour * 60 + ring->minute;
                rings[at]++;
                clock->ringing.stop();
                return;
            }
            if (const std::optional<MissedAlarm> missed = clock->ringing.missed()) {
                const LocalMinute day = now() - now() % MINUTES_A_DAY - missed->days_ago * MINUTES_A_DAY;
                told[day + missed->hour * 60 + missed->minute]++;
                clock->ringing.missed_was_told();
            }
        } catch (const Crash &) {
            restart();
        }
    }

    void awake(uint32_t milliseconds)
    {
        for (uint32_t passed = 0; passed < milliseconds; passed += 250) {
            fake_ms() += 250;
            tick();
        }
    }

    bool fits(const Alarm &alarm, LocalMinute at) const
    {
        return alarm.hour * 60 + alarm.minute == at % MINUTES_A_DAY && (!alarm.days || (alarm.days >> weekday_of(at) & 1));
    }

    /* The minutes from..to passed unseen, or one by one; the watch is awake at `to` and stays so for a while. */
    void expect(LocalMinute from, LocalMinute to)
    {
        for (size_t slot = 0; slot < alarms.size(); slot++) {
            std::optional<LocalMinute> last_missed;
            for (LocalMinute at = std::max(from, written[slot]) + 1; at <= to; at++) {
                if (!alarms[slot].is_on || !fits(alarms[slot], at)) continue;
                if (to - at <= Alarms::MOST_LATE_MIN) {
                    due.insert(at);
                    last_missed.reset();
                    if (!alarms[slot].days) alarms[slot].is_on = false;
                } else if (!alarms[slot].days) last_missed = at;
            }
            if (last_missed) must_tell.insert(*last_missed);
        }
    }

    void live()
    {
        const LocalMinute from = now();
        const int kind = any(0, 5);
        const uint32_t minutes = any(0, 2) ? any(0, 20) : any(0, 40 * 60);
        if (any(0, 2) == 0) (any(0, 1) ? store.crash_before : store.crash_after) = any(0, 2);
        if (kind == 0) {
            awake(minutes % 90 * A_MINUTE);
            for (LocalMinute at = from; at < now(); at++) expect(at, at + 1);
        } else {
            if (kind <= 2) clock.reset();
            fake_ms() += minutes * A_MINUTE;
            if (kind <= 2) restart();
            expect(from, now());
        }
        if (kind == 5) {
            rtc.set(local_time_at(rtc.now() + any(-2, 2)));
            clock->time.look_again_soon();
        }
        const LocalMinute then = now();
        awake(8000);
        for (LocalMinute at = then; at < now(); at++) expect(at, at + 1);
        while (rtc.now() % 60 < 5 || rtc.now() % 60 > 45) {
            const LocalMinute before = now();
            awake(1000);
            if (now() > before) expect(before, now());
        }
        store.crash_before = store.crash_after = -1;
        awake(1000);
    }

    bool agrees(uint32_t seed)
    {
        bool is_right = true;
        const auto wrong = [&](const char *what, LocalMinute at) {
            printf("       seed %u: %s, day %d %02d:%02d\n", unsigned(seed), what, at / MINUTES_A_DAY, at % MINUTES_A_DAY / 60, at % 60);
            is_right = false;
        };
        for (const auto &[at, times] : rings) {
            if (times > 1) wrong("rang twice", at);
            if (!due.count(at)) wrong("rang, was not due", at);
        }
        for (const LocalMinute at : due) {
            if (!rings.count(at) && !store.saved_and_crashed.count(at)) wrong("silent", at);
        }
        for (const LocalMinute at : must_tell) {
            if (!told.count(at)) wrong("not told", at);
        }
        for (const auto &[at, times] : told) {
            if (!must_tell.count(at)) wrong("told, was not missed", at);
        }
        return is_right;
    }

    std::mt19937 random;
    FakeRtc rtc;
    CrashingStore store{ rtc };
    std::optional<WholeClock> clock;
    std::array<Alarm, Alarms::SLOTS> alarms;
    std::array<LocalMinute, Alarms::SLOTS> written{};
    std::map<LocalMinute, int> rings, told;
    std::set<LocalMinute> due, must_tell;
};

}   // namespace

TEST(crash_while_saving_makes_no_alarm_silent_or_ring_twice)
{
    size_t rings = 0, told = 0, crashed = 0;
    int wrong = 0;
    for (uint32_t seed = 1; seed <= 1500 && wrong < 4; seed++) {
        Life life(seed);
        for (int event = 0; event < 25; event++) life.live();
        if (!life.agrees(seed)) wrong++;
        rings += life.rings.size();
        told += life.told.size();
        crashed += life.store.saved_and_crashed.size();
    }
    printf("       %zu rings, %zu told, %zu crashes after the saving\n", rings, told, crashed);
    EXPECT_EQ(wrong, 0);
    EXPECT_TRUE(rings > 1000 && told > 300);
}
#endif /* LIFECYCLE_HOST_TEST */
