/**
 * @file  fake_alarms.h
 * @brief Alarms in no file, that ring and are snoozed when the test says so, by the rules in services/clock/clock.h.
 */
#pragma once

#include "services/clock/clock.h"

#include <array>

namespace alarms {

class FakeAlarms final : public Alarms {
public:
    std::optional<Alarm> read(size_t slot) const override
    {
        times_read++;
        return slot < SLOTS ? slots[slot] : std::nullopt;
    }
    bool write(size_t slot, const Alarm &alarm) override
    {
        writes++;
        if (slot >= SLOTS || alarm.hour > 23 || alarm.minute > 59) return false;
        slots[slot] = alarm;
        return can_save;
    }
    bool remove(size_t slot) override
    {
        slots[slot].reset();
        return can_save;
    }
    /* As if it were 10:09, whatever the days are, and a minute more for each slot: a mixed-up one or an old time shows. */
    std::optional<uint32_t> rings_in_s(size_t slot) override
    {
        if (!knows_the_time || !slots[slot] || !slots[slot]->is_on) return std::nullopt;
        const int minutes = slots[slot]->hour * 60 + slots[slot]->minute - (10 * 60 + 9);
        return static_cast<uint32_t>((minutes > 0 ? minutes : minutes + 24 * 60) + static_cast<int>(slot)) * 60;
    }
    std::optional<Snooze> snoozed() const override { return snooze; }
    void cancel_snooze() override { snooze.reset(); }

    void ring(size_t slot)
    {
        if (!slots[slot]->days) slots[slot]->is_on = false;
    }
    void ring_and_snooze(size_t slot)
    {
        ring(slot);
        snooze = Snooze{ slot, slots[slot]->hour, slots[slot]->minute, 9 * 60 * 1000 };
    }

    std::array<std::optional<Alarm>, SLOTS> slots;
    std::optional<Snooze> snooze;
    bool knows_the_time = true;
    bool can_save = true;
    int writes = 0;
    mutable int times_read = 0;
};

constexpr uint8_t WEEKDAYS = 0x3E, WEEKENDS = 0x41;

}   // namespace alarms
