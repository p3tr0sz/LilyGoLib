/**
 * @file  model_of_alarms.h
 * @brief What the alarms ring and tell, found by a look at every minute one by one: written differently from what it checks.
 */
#pragma once

#include "services/clock/alarm_rule.h"
#include "services/clock/clock.h"

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>

inline bool is_at(const Alarm &alarm, LocalMinute at)
{
    if (!alarm.is_on || alarm.hour * 60 + alarm.minute != at % MINUTES_A_DAY) return false;
    return !alarm.days || (alarm.days >> weekday_of(at) & 1);
}

/* "ring 701", "told 0 701", "taken back 0" */
typedef std::vector<std::string> Log;

inline std::string clock_text(LocalMinute at) { return std::to_string(at % MINUTES_A_DAY / 60 * 100 + at % 60); }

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
        own.rang_late.reset();
    }

    void start(LocalMinute now) { start(now, now); }

    void network_after_lost_power(LocalMinute now)
    {
        for (Slot &slot : slots_) {
            slot.last_ring.reset();
            comes_on_again_if_too_early(slot, now);
        }
        start(now, now - Alarms::MOST_LATE_MIN - 1);
    }

    void network_sets(LocalMinute now)
    {
        const bool is_forward = now > last_ + SMALL;
        if (now < last_ || is_forward) {
            for (Slot &slot : slots_) comes_on_again_if_too_early(slot, now);
        }
        if (now < last_) goes_back(now);
        for (Slot &slot : slots_) {
            if (is_forward) jumps_forward(slot, now);
        }
        look(now);
    }

    void person_sets(LocalMinute now)
    {
        if (now == last_) return;
        for (size_t slot = 0; slot < slots_.size(); slot++) {
            was_not_missed_after(slot, now);
            slots_[slot].over_until = now - 1;
            save(slots_[slot], now - 1);
            slots_[slot].before.reset();
            slots_[slot].rang_late.reset();
        }
        start_ = now - 1;
        look(now);
    }

    /* A clock that ran from 2000 on is another minute than any. */
    void person_after_lost_power(LocalMinute now)
    {
        last_ = 0;
        for (Slot &slot : slots_) {
            slot.missed.reset();
            slot.told.reset();
        }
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
                if (own.missed && (!next || *own.missed < *slots_[*next].missed)) next = slot;
            }
            if (!next) return;
            const LocalMinute at = *slots_[*next].missed;
            log.push_back("told " + std::to_string(*next) + " " + clock_text(at));
            for (Slot &slot : slots_) {
                if (slot.missed != at) continue;
                slot.told = at;
                slot.missed.reset();
                save(slot, slot.over_until);
            }
        }
    }

    Log log;
    int64_t real_s = 0, ring_began_at_s = 0;        /* whatever the clock says; to be set before each call */

private:
    static constexpr LocalMinute SMALL = 2;         /* a correction */

    struct LastRing {
        LocalMinute minute;
        int64_t began_at_s;
    };

    struct Slot {
        Alarm alarm{ 0, 0, 0, false };
        LocalMinute over_until = 0;                 /* rings in later minutes */
        LocalMinute saved = 0;                      /* the same, after a restart */
        std::optional<LocalMinute> before;          /* the same, if the clock was wrong since the start */
        std::optional<LocalMinute> missed, told;
        std::optional<LocalMinute> rang_late;       /* "Once", for a minute before the start: too early if it comes again */
        std::optional<LastRing> last_ring;          /* since the start; else only the file knows of one */

        /* By that much the minute of a ring may be ahead and is not repeated. */
        LocalMinute small_correction() const { return last_ring ? 0 : SMALL; }
    };

    void start(LocalMinute now, LocalMinute without_the_file)
    {
        start_ = last_ = now;
        for (Slot &slot : slots_) {
            slot.before = slot.saved;
            slot.over_until = slot.saved > now + SMALL ? without_the_file : slot.saved;
            save(slot, slot.over_until);
            slot.missed.reset();
            slot.told.reset();
            slot.last_ring.reset();
        }
        look(now);
    }

    /* Only if it rings at another time with it, or the saved one is ahead. */
    static void save(Slot &slot, LocalMinute counts_after)
    {
        if (slot.saved > counts_after + SMALL) slot.saved = counts_after;
        for (LocalMinute at = std::min(slot.saved, counts_after) + 1; at <= std::max(slot.saved, counts_after); at++) {
            if (!is_at(slot.alarm, at)) continue;
            slot.saved = counts_after;
            return;
        }
    }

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
            if (slot.missed == rung) slot.missed.reset();
            if (slot.told == rung) take_back(index);
            if (!slot.alarm.days) {
                slot.alarm.is_on = false;
                slot.rang_late = *rung <= start_ ? rung : std::nullopt;
            }
            slot.before = rung;
            slot.last_ring = LastRing{ *rung, ring_began_at_s };
            slot.over_until = now;
            slot.saved = *rung;
        } else if (missed) {
            slot.over_until = now;
            if (slot.told == missed) save(slot, now);
            else slot.missed = missed;
        } else {
            slot.over_until = std::max(slot.over_until, now);       /* one with days that was missed is told to nobody, and not written */
        }
    }

    void goes_back(LocalMinute now)
    {
        const bool was_never_right = now < start_;
        for (size_t index = 0; index < slots_.size(); index++) {
            Slot &slot = slots_[index];
            was_not_missed_after(index, now);
            const bool counts = was_never_right && slot.before && *slot.before <= now + slot.small_correction();
            slot.over_until = counts ? *slot.before : now - 1;
            if (slot.before && *slot.before > slot.over_until) slot.before.reset();
            if (!slot.missed) save(slot, slot.over_until);
        }
        start_ = std::min(start_, now);
    }

    /* The clock shows what it would show if it had been right at the last ring. */
    bool is_same_ring(const Slot &slot, LocalMinute now) const
    {
        return slot.last_ring && slot.last_ring->minute + (real_s - slot.last_ring->began_at_s) / 60 < now + SMALL;
    }

    void jumps_forward(Slot &slot, LocalMinute now)
    {
        LocalMinute over_until = slot.over_until;
        if (slot.before && *slot.before <= now + SMALL) over_until = std::max(over_until, *slot.before);
        if (is_same_ring(slot, now)) over_until = std::max(over_until, slot.last_ring->minute);
        if (over_until == slot.over_until) return;
        slot.over_until = over_until;
        save(slot, over_until);
    }

    void comes_on_again_if_too_early(Slot &slot, LocalMinute now)
    {
        if (!slot.rang_late || *slot.rang_late <= now + slot.small_correction()) return;
        slot.rang_late.reset();
        slot.before.reset();
        slot.alarm.is_on = true;
        slot.over_until = slot.saved = now - 1;
    }

    void was_not_missed_after(size_t slot, LocalMinute now)
    {
        if (slots_[slot].missed && *slots_[slot].missed > now) slots_[slot].missed.reset();
        if (slots_[slot].told && *slots_[slot].told > now) take_back(slot);
    }

    void take_back(size_t slot)
    {
        log.push_back("taken back " + std::to_string(slot));
        slots_[slot].told.reset();
    }

    std::array<Slot, Alarms::SLOTS> slots_;
    LocalMinute start_, last_;
};
