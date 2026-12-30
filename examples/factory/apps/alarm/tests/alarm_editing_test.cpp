#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarm_editing_test.cpp
 * @brief Each change of an alarm: what holds afterwards, in which slot, and what the person is to be told.
 */
#include "apps/alarm/application/alarm_editing.h"
#include "fake_alarms.h"
#include "tools/host_test.h"

using namespace alarms;

namespace {

std::optional<int64_t> now_s;

struct Bench {
    FakeAlarms alarms;
    AlarmEditing editing{ alarms, [] { return now_s; } };

    bool holds(size_t slot, const Alarm &expected) { return alarms.slots[slot] && is_same(*alarms.slots[slot], expected); }
};

/* As FakeAlarms counts: from 10:09 on a Friday, and a minute more for each slot. */
constexpr uint32_t in_s(uint32_t hours, uint32_t minutes) { return (hours * 60 + minutes) * 60; }

}   // namespace

TEST(editing_adds_an_alarm_that_is_on_and_rings_once)
{
    Bench b;
    const Change change = b.editing.add(6, 45);
    EXPECT_TRUE(b.holds(0, { 6, 45, 0, true }));
    EXPECT_TRUE(change.is_saved);
    EXPECT_TRUE(change.rings_in_s == in_s(20, 36));
    EXPECT_FALSE(change.ended_snooze);
}

TEST(editing_adds_in_the_first_free_slot_and_no_fifth)
{
    Bench b;
    for (uint8_t hour = 1; hour <= 4; hour++) {
        EXPECT_TRUE(b.editing.has_room());
        EXPECT_TRUE(b.editing.add(hour, 0).is_saved);
    }
    EXPECT_FALSE(b.editing.has_room());
    const Change fifth = b.editing.add(5, 0);
    EXPECT_FALSE(fifth.is_saved);
    EXPECT_FALSE(fifth.rings_in_s.has_value());
    for (uint8_t slot = 0; slot < 4; slot++) EXPECT_TRUE(b.holds(slot, { uint8_t(slot + 1), 0, 0, true }));
    b.editing.remove(1);
    EXPECT_TRUE(b.editing.has_room());
    EXPECT_TRUE(b.editing.add(5, 0).rings_in_s == in_s(18, 52));
    EXPECT_TRUE(b.holds(1, { 5, 0, 0, true }));
    EXPECT_TRUE(b.holds(2, { 3, 0, 0, true }));
}

TEST(editing_suggests_the_time_now_and_seven_when_nobody_knows_it)
{
    Bench b;
    static const struct { int64_t second; uint8_t hour, minute; } CASES[] = {
        { 20000 * 86400LL, 0, 0 }, { 20000 * 86400LL + 59, 0, 0 }, { 20000 * 86400LL + 86399, 23, 59 },
        { 20000 * 86400LL + 10 * 3600 + 9 * 60, 10, 9 },
    };
    for (const auto &one : CASES) {
        now_s = one.second;
        EXPECT_TRUE(is_same(b.editing.suggested(), { one.hour, one.minute, 0, true }));
    }
    now_s.reset();
    EXPECT_TRUE(is_same(b.editing.suggested(), { 7, 0, 0, true }));
}

TEST(editing_the_time_switches_the_alarm_on_and_keeps_its_days)
{
    for (const bool was_on : { false, true }) {
        Bench b;
        b.alarms.slots[2] = Alarm{ 9, 0, WEEKENDS, was_on };
        const Change change = b.editing.set_time(2, 10, 1);
        EXPECT_TRUE(b.holds(2, { 10, 1, WEEKENDS, true }));
        EXPECT_TRUE(change.is_saved);
        EXPECT_TRUE(change.rings_in_s == in_s(23, 54));
    }
}

TEST(editing_the_switch_changes_nothing_else_and_says_when_it_rings_only_if_it_does)
{
    Bench b;
    b.alarms.slots[0] = Alarm{ 9, 0, WEEKENDS, false };
    EXPECT_TRUE(b.editing.switch_to(0, true).rings_in_s == in_s(22, 51));
    EXPECT_TRUE(b.holds(0, { 9, 0, WEEKENDS, true }));
    EXPECT_FALSE(b.editing.switch_to(0, false).rings_in_s.has_value());
    EXPECT_TRUE(b.holds(0, { 9, 0, WEEKENDS, false }));
}

TEST(editing_the_days_leaves_the_switch_and_says_when_it_rings_if_it_is_on_and_they_are_others)
{
    static const struct { uint8_t before; bool is_on; uint8_t after; std::optional<uint32_t> rings_in_s; } CASES[] = {
        { 0, true, WEEKDAYS, in_s(70, 51) }, { WEEKENDS, true, WEEKDAYS, in_s(70, 51) }, { WEEKENDS, true, 0, in_s(22, 51) },
        { WEEKENDS, false, WEEKDAYS, {} }, { WEEKENDS, false, 0, {} }, { 0, false, 0, {} },
        { 0, true, 0, {} }, { WEEKDAYS, true, WEEKDAYS, {} },
    };
    for (const auto &one : CASES) {
        Bench b;
        b.alarms.slots[0] = Alarm{ 9, 0, one.before, one.is_on };
        const Change change = b.editing.set_days(0, one.after);
        EXPECT_TRUE(b.holds(0, { 9, 0, one.after, one.is_on }));
        EXPECT_TRUE(change.is_saved);
        EXPECT_TRUE(change.rings_in_s == one.rings_in_s);
    }
}

TEST(editing_the_days_says_no_time_when_the_watch_does_not_know_it)
{
    Bench b;
    b.alarms.slots[0] = Alarm{ 9, 0, WEEKENDS, true };
    b.alarms.knows_the_time = false;
    const Change change = b.editing.set_days(0, WEEKDAYS);
    EXPECT_TRUE(change.is_saved);
    EXPECT_FALSE(change.rings_in_s.has_value());
}

TEST(editing_the_days_of_a_once_alarm_that_is_off_switches_it_on_and_says_when_it_rings)
{
    Bench b;
    b.alarms.slots[0] = Alarm{ 9, 0, 0, false };
    const Change change = b.editing.set_days(0, WEEKDAYS);
    EXPECT_TRUE(b.holds(0, { 9, 0, WEEKDAYS, true }));
    EXPECT_TRUE(change.is_saved);
    EXPECT_TRUE(change.rings_in_s == in_s(70, 51));
    EXPECT_TRUE(b.editing.set_days(0, 0).rings_in_s == in_s(22, 51));
    EXPECT_TRUE(b.holds(0, { 9, 0, 0, true }));
}

TEST(editing_the_days_switches_a_once_alarm_on_also_when_it_was_not_saved)
{
    Bench b;
    b.alarms.slots[0] = Alarm{ 9, 0, 0, false };
    b.alarms.can_save = false;
    EXPECT_FALSE(b.editing.set_days(0, WEEKDAYS).is_saved);
    EXPECT_TRUE(b.holds(0, { 9, 0, WEEKDAYS, true }));
}

TEST(editing_says_that_a_change_was_not_saved_and_it_holds_all_the_same)
{
    Bench b;
    b.alarms.can_save = false;
    EXPECT_FALSE(b.editing.add(6, 45).is_saved);
    EXPECT_TRUE(b.holds(0, { 6, 45, 0, true }));
    EXPECT_FALSE(b.editing.set_time(0, 7, 0).is_saved);
    EXPECT_FALSE(b.editing.set_days(0, WEEKDAYS).is_saved);
    EXPECT_FALSE(b.editing.switch_to(0, false).is_saved);
    EXPECT_TRUE(b.holds(0, { 7, 0, WEEKDAYS, false }));
    EXPECT_FALSE(b.editing.remove(0).is_saved);
    EXPECT_FALSE(b.alarms.slots[0].has_value());
}

/* Whoever confirms the same time again after "The change was not saved" wants it saved now. */
TEST(editing_writes_again_what_did_not_change)
{
    Bench b;
    b.alarms.can_save = false;
    b.editing.add(6, 45);
    b.alarms.can_save = true;
    b.alarms.writes = 0;
    EXPECT_TRUE(b.editing.set_time(0, 6, 45).is_saved);
    EXPECT_EQ(b.alarms.writes, 1);
}

TEST(editing_an_alarm_that_is_gone_brings_none_back)
{
    Bench b;
    EXPECT_FALSE(b.editing.set_time(1, 7, 0).is_saved);
    EXPECT_FALSE(b.editing.switch_to(1, true).is_saved);
    EXPECT_FALSE(b.editing.set_days(1, WEEKDAYS).is_saved);
    EXPECT_FALSE(b.editing.set_time(Alarms::SLOTS, 7, 0).is_saved);
    for (const auto &slot : b.alarms.slots) EXPECT_FALSE(slot.has_value());
    EXPECT_EQ(b.alarms.writes, 0);
}

/* It rang once and is off by now, or it rings on days and stayed on. */
TEST(editing_ends_the_snooze_of_an_alarm_that_is_changed_switched_off_or_deleted)
{
    static const struct { Change (*change)(AlarmEditing &); bool ends; } CASES[] = {
        { [](AlarmEditing &editing) { return editing.remove(1); }, true },
        { [](AlarmEditing &editing) { return editing.set_time(1, 7, 31); }, true },
        { [](AlarmEditing &editing) { return editing.set_time(1, 8, 30); }, true },
        { [](AlarmEditing &editing) { return editing.set_days(1, WEEKENDS); }, true },
        { [](AlarmEditing &editing) { return editing.set_time(1, 7, 30); }, false },
        { [](AlarmEditing &editing) { return editing.switch_to(1, true); }, false },
        { [](AlarmEditing &editing) { return editing.add(9, 0); }, false },
        { [](AlarmEditing &editing) { return editing.remove(0); }, false },
        { [](AlarmEditing &editing) { return editing.set_time(0, 12, 0); }, false },
        { [](AlarmEditing &editing) { return editing.switch_to(0, false); }, false },
        { [](AlarmEditing &editing) { return editing.set_days(0, 1); }, false },
    };
    for (const uint8_t days : { uint8_t(0), WEEKDAYS }) {
        for (const bool can_save : { true, false }) {
            for (const auto &one : CASES) {
                Bench b;
                b.alarms.slots[0] = b.alarms.slots[1] = Alarm{ 7, 30, days, true };
                b.alarms.ring_and_snooze(1);
                b.alarms.can_save = can_save;
                EXPECT_EQ(one.change(b.editing).ended_snooze, one.ends);
                EXPECT_EQ(b.editing.snoozed().has_value(), !one.ends);
            }
        }
    }
}

TEST(editing_ends_the_snooze_when_an_alarm_that_is_on_is_switched_off)
{
    Bench b;
    b.alarms.slots[1] = Alarm{ 7, 30, WEEKDAYS, true };
    b.alarms.ring_and_snooze(1);
    EXPECT_TRUE(b.editing.switch_to(1, false).ended_snooze);
    EXPECT_FALSE(b.editing.snoozed().has_value());
}

/* On again for tomorrow, and still snoozed for today. */
TEST(editing_ends_the_snooze_of_a_once_alarm_that_came_on_again_when_it_goes_off)
{
    Bench b;
    b.alarms.slots[1] = Alarm{ 7, 30, 0, true };
    b.alarms.ring_and_snooze(1);
    b.editing.switch_to(1, true);
    EXPECT_TRUE(b.editing.snoozed().has_value());
    EXPECT_TRUE(b.editing.switch_to(1, false).ended_snooze);
}

TEST(editing_keeps_the_snooze_when_the_same_days_are_picked)
{
    Bench b;
    b.alarms.slots[0] = Alarm{ 7, 30, WEEKDAYS, true };
    b.alarms.ring_and_snooze(0);
    EXPECT_FALSE(b.editing.set_days(0, WEEKDAYS).ended_snooze);
    EXPECT_TRUE(b.editing.snoozed().has_value());
}

TEST(editing_cancels_a_snooze_once)
{
    Bench b;
    EXPECT_FALSE(b.editing.cancel_snooze());
    b.alarms.slots[0] = Alarm{ 7, 30, 0, true };
    b.alarms.ring_and_snooze(0);
    EXPECT_TRUE(b.editing.cancel_snooze());
    EXPECT_FALSE(b.editing.cancel_snooze());
    EXPECT_FALSE(b.editing.snoozed().has_value());
}
#endif /* LIFECYCLE_HOST_TEST */
