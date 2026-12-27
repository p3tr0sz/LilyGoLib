#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  restarts_against_a_model_test.cpp
 * @brief Host test with random restarts, sleeps, lost power, corrections of the clock and messages that block a notice,
 *        against a model that looks at every minute one by one. A restart changes nothing of what rings and is told.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <algorithm>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int ROUNDS = 400, EVENTS = 60;
constexpr LocalTime RTC_WITHOUT_POWER = { 2000, 1, 1, 0, 0, 0 };

bool is_at(const Alarm &alarm, LocalMinute at)
{
    if (!alarm.is_on || alarm.hour * 60 + alarm.minute != at % MINUTES_A_DAY) return false;
    return !alarm.days || (alarm.days >> weekday_of(at) & 1);
}

/* "ring 701", "told 0 701", "taken back 0" */
typedef std::vector<std::string> Log;

std::string clock_text(LocalMinute at) { return std::to_string(at % MINUTES_A_DAY / 60 * 100 + at % 60); }

class Model {
public:
    explicit Model(LocalMinute now) : start_(now), last_(now)
    {
        for (Slot &slot : slots_) slot.over_until = slot.saved = now;
    }

    void write(size_t slot, const Alarm &alarm, LocalMinute now)
    {
        Slot &own = slots_[slot];
        own.alarm = alarm;
        own.over_until = own.saved = now;
        own.before.reset();
    }

    void start(LocalMinute now)
    {
        start_ = last_ = now;
        for (Slot &slot : slots_) {
            slot.over_until = slot.saved;
            slot.before = slot.saved;
            slot.missed.reset();
        }
        look(now);
    }

    void network_sets(LocalMinute now)
    {
        if (now < last_) goes_back(now);
        look(now);
    }

    void person_sets(LocalMinute now)
    {
        if (now == last_) return;
        for (size_t slot = 0; slot < slots_.size(); slot++) {
            was_not_missed_after(slot, now);
            slots_[slot].over_until = slots_[slot].saved = now - 1;
            slots_[slot].before.reset();
        }
        start_ = now - 1;
        look(now);
    }

    /* A clock that ran from 2000 on is another minute than any. */
    void person_after_lost_power(LocalMinute now)
    {
        last_ = 0;
        for (Slot &slot : slots_) slot.missed.reset();
        person_sets(now);
    }

    void look(LocalMinute now)
    {
        last_ = now;
        std::vector<LocalMinute> rings;
        for (size_t slot = 0; slot < slots_.size(); slot++) look_at(slot, now, rings);
        std::sort(rings.begin(), rings.end());
        rings.erase(std::unique(rings.begin(), rings.end()), rings.end());
        for (const LocalMinute at : rings) log.push_back("ring " + clock_text(at));
    }

    void tell()
    {
        while (true) {
            std::optional<size_t> next;
            for (size_t slot = 0; slot < slots_.size(); slot++) {
                const Slot &own = slots_[slot];
                if (own.missed && !own.is_told && (!next || *own.missed < *slots_[*next].missed)) next = slot;
            }
            if (!next) return;
            const LocalMinute at = *slots_[*next].missed;
            log.push_back("told " + std::to_string(*next) + " " + clock_text(at));
            for (Slot &slot : slots_) {
                if (!slot.missed || *slot.missed != at || slot.is_told) continue;
                slot.is_told = true;
                slot.saved = slot.over_until;
            }
        }
    }

    Log log;

private:
    struct Slot {
        Alarm alarm{ 0, 0, 0, false };
        LocalMinute over_until = 0;                 /* rings in later minutes */
        LocalMinute saved = 0;                      /* the same, after a restart */
        std::optional<LocalMinute> before;          /* the same, if the clock was wrong since the start */
        std::optional<LocalMinute> missed;
        bool is_told = false;
    };

    void look_at(size_t index, LocalMinute now, std::vector<LocalMinute> &rings)
    {
        Slot &slot = slots_[index];
        std::optional<LocalMinute> rung, missed;
        for (LocalMinute at = slot.over_until + 1; at <= now; at++) {
            if (!is_at(slot.alarm, at)) continue;
            if (at >= now - Alarms::MOST_LATE_MIN) rung = at;
            else if (!slot.alarm.days) missed = at;
        }
        if (rung) {
            rings.push_back(*rung);
            if (slot.missed == rung) take_back(index);
            if (!slot.alarm.days) slot.alarm.is_on = false;
            slot.before = rung;
            slot.over_until = slot.saved = now;
        } else if (missed) {
            slot.over_until = now;
            if (slot.missed == missed && slot.is_told) slot.saved = now;
            else slot.is_told = false;
            slot.missed = missed;
        } else {
            slot.over_until = now;
            /* One with days that was missed is told to nobody, and nothing is written then. */
            for (LocalMinute at = slot.saved + 1; at <= now && !is_at(slot.alarm, at); at++) slot.saved = at;
        }
    }

    void goes_back(LocalMinute now)
    {
        const bool was_never_right = now < start_;
        for (size_t index = 0; index < slots_.size(); index++) {
            Slot &slot = slots_[index];
            was_not_missed_after(index, now);
            slot.over_until = was_never_right && slot.before && *slot.before <= now ? *slot.before : now - 1;
            if (!slot.missed || slot.is_told) slot.saved = slot.over_until;
        }
        start_ = was_never_right ? now : std::min(start_, now - 1);
    }

    void was_not_missed_after(size_t slot, LocalMinute now)
    {
        if (slots_[slot].missed && *slots_[slot].missed > now) take_back(slot);
    }

    void take_back(size_t slot)
    {
        if (slots_[slot].is_told) log.push_back("taken back " + std::to_string(slot));
        slots_[slot].missed.reset();
        slots_[slot].is_told = false;
    }

    std::array<Slot, Alarms::SLOTS> slots_;
    LocalMinute start_, last_;
};

struct Life {
    explicit Life(uint32_t seed) : random(seed), watch({ 2026, 12, 26, 6, 50, 10 }, random()), model(now())
    {
        for (size_t slot = 0; slot < Alarms::SLOTS; slot++) write(slot);
    }

    int any(int from, int to) { return std::uniform_int_distribution<int>(from, to)(random); }
    LocalMinute now() const { return minute_of(watch.rtc.now()); }

    void write(size_t slot)
    {
        const Alarm alarm = { uint8_t(any(6, 8)), uint8_t(any(0, 5) * 10 + any(0, 1)), uint8_t(any(0, 2) ? 0 : any(1, 127)),
                              any(0, 5) != 0 };
        watch.alarms().write(slot, alarm);
        model.write(slot, alarm, now());
    }

    void tick()
    {
        fake_ms() += 250;
        if (const std::optional<Ring> ring = watch.ringing().tick()) {
            log.push_back("ring " + std::to_string(ring->hour * 100 + ring->minute));
            watch.ringing().stop();
            rang_at_ms = fake_ms();
            return;
        }
        if (const std::optional<size_t> slot = watch.ringing().untrue_notice()) {
            log.push_back("taken back " + std::to_string(*slot));
            watch.ringing().untrue_notice_was_taken_back();
        }
        if (is_message_open) return;
        if (const std::optional<MissedAlarm> missed = watch.ringing().missed()) {
            log.push_back("told " + std::to_string(missed->slot) + " " + std::to_string(missed->hour * 100 + missed->minute));
            watch.ringing().missed_was_told();
        }
    }

    /* Until all rang and was told. */
    void settle()
    {
        for (int i = 0; i < 24; i++) tick();
    }

    /* So that no minute ends in what comes next. */
    void leave_the_edge_of_the_minute()
    {
        while (watch.rtc.now() % 60 < 5 || watch.rtc.now() % 60 > 30) tick();
        model.look(now());
    }

    void set_clock(LocalSecond to)
    {
        const LocalTime time = local_time_at(to - to % 60 + 20);
        if (any(0, 2)) {
            event += " network";
            watch.network_sets(time);
            settle();
            model.network_sets(now());
        } else {
            event += " person";
            watch.person_sets(time);
            settle();
            model.person_sets(now());
        }
    }

    /* A ring within two minutes of the last one is in every_correction_test.cpp. */
    bool may_go_back() const { return fake_ms() - rang_at_ms > 3 * A_MINUTE; }

    void live()
    {
        const int kind = any(0, 9);
        const uint32_t minutes = any(0, 3) ? any(0, 25) : any(0, 3 * 24 * 60);
        event = std::to_string(kind) + " " + std::to_string(minutes);
        if (kind <= 2) {
            watch.sleep(minutes * A_MINUTE);
        } else if (kind <= 5) {
            watch.restart_after(minutes * A_MINUTE);
            settle();
            return model.start(now());
        } else if (kind == 6) {                                         /* the RTC lost its power */
            const LocalSecond then = watch.rtc.now();
            watch.stop();
            watch.rtc.set(RTC_WITHOUT_POWER);
            watch.start();
            for (int second = 0; second < 5; second++) tick();
            const LocalTime time = local_time_at((then / 60 + minutes) * 60 + 20);
            const bool is_by_network = any(0, 1);
            if (is_by_network) watch.network_sets(time);
            else watch.person_sets(time);
            settle();
            if (!is_by_network) model.person_after_lost_power(now());
            else model.start(now());
            return;
        } else if (kind == 7) {
            if (!may_go_back()) return;
            return set_clock(watch.rtc.now() + 60 * LocalSecond(any(-120, 120)));
        } else if (kind == 8) {                                         /* wrong since the start, by hours or days */
            if (!may_go_back()) return;
            const LocalSecond then = watch.rtc.now();
            watch.stop();
            watch.rtc.set(local_time_at((then / 60 + any(3, 5000)) * 60 + 20));
            watch.start();
            settle();
            model.start(now());
            if (!is_message_open) model.tell();
            if (!may_go_back()) return;
            return set_clock(then + 60 * minutes);
        } else if (any(0, 1)) {
            is_message_open = !is_message_open;
        } else {
            write(size_t(any(0, 3)));
        }
        settle();
        model.look(now());
    }

    bool agrees()
    {
        if (!is_message_open) model.tell();
        std::sort(log.begin(), log.end());
        std::sort(model.log.begin(), model.log.end());
        const bool is_same = log == model.log;
        if (!is_same) {
            printf("       event %s, now %s\n", event.c_str(), clock_text(now()).c_str());
            for (const std::string &line : log) printf("         watch: %s\n", line.c_str());
            for (const std::string &line : model.log) printf("         model: %s\n", line.c_str());
        }
        happened += log.size();
        log.clear();
        model.log.clear();
        return is_same;
    }

    std::mt19937 random;
    WatchWithAClock watch;
    Model model;
    Log log;
    std::string event;
    uint32_t rang_at_ms = 0;
    bool is_message_open = false;
    size_t happened = 0;
};

}   // namespace

TEST(restarts_change_nothing_of_what_rings_and_what_is_told)
{
    size_t happened = 0;
    for (uint32_t seed = 1; seed <= ROUNDS; seed++) {
        Life life(seed);
        for (int event = 0; event < EVENTS; event++) {
            life.leave_the_edge_of_the_minute();
            life.live();
            const bool agrees = life.agrees();
            EXPECT_TRUE(agrees);
            if (agrees) continue;
            printf("       seed %u, event %d\n", unsigned(seed), event);
            return;
        }
        happened += life.happened;
    }
    EXPECT_TRUE(happened > ROUNDS * EVENTS / 8);           /* it was not quiet all the time */
}
#endif /* LIFECYCLE_HOST_TEST */
