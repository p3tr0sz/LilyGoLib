#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  days_and_next_ring_test.cpp
 * @brief What is said after one change of the days after the other: today, tomorrow, over midnight, and "Once" again.
 */
#include "apps/alarm/application/alarm_editing.h"
#include "apps/alarm/domain/time_words.h"
#include "fake_alarms.h"
#include "tools/host_test.h"

#include <string>

using namespace alarms;

namespace {

constexpr uint8_t SUNDAYS = 1 << 0, MONDAYS = 1 << 1, SATURDAYS = 1 << 6;
constexpr int SATURDAY_7_00 = FakeAlarms::SATURDAY + 7 * 60, SATURDAY_23_59 = FakeAlarms::SATURDAY + 23 * 60 + 59;

struct Editor {
    Editor(int now, const Alarm &alarm, size_t in_slot = 0) : slot(in_slot)
    {
        alarms.now = now;
        alarms.slots[slot] = alarm;
    }

    std::string said_after(uint8_t days)
    {
        const Change change = editing.set_days(slot, days);
        EXPECT_TRUE(change.is_saved);
        if (!change.rings_in_s) return "";
        RingsInText text;
        write_rings_in(*change.rings_in_s, text);
        return text;
    }

    const size_t slot;
    FakeAlarms alarms;
    AlarmEditing editing{ alarms, [] { return std::optional<int64_t>(); } };
};

}   // namespace

TEST(days_of_an_alarm_later_today_say_today_tomorrow_or_the_day_that_is_next)
{
    Editor editor(SATURDAY_7_00, { 9, 0, 0, true });
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 50 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 26 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS | SATURDAYS), "Rings in 2 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 26 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 50 h 0 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 2 h 0 min");
}

TEST(days_of_an_alarm_whose_time_is_over_today_say_next_week_and_without_the_last_one_tomorrow)
{
    Editor editor(SATURDAY_7_00, { 6, 0, 0, true });
    EXPECT_EQ(editor.said_after(SATURDAYS), "Rings in 167 h 0 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 23 h 0 min");
}

TEST(days_changed_before_and_after_midnight_count_from_the_time_of_each_change)
{
    Editor editor(SATURDAY_23_59, { 0, 30, 0, true });
    EXPECT_EQ(editor.said_after(SUNDAYS), "Rings in 31 min");
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 24 h 31 min");
    editor.alarms.now += 2;
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 29 min");
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 24 h 29 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 29 min");
}

TEST(days_of_an_alarm_that_is_off_and_stays_off_say_nothing)
{
    Editor editor(SATURDAY_7_00, { 9, 0, MONDAYS, false });
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "");
    EXPECT_EQ(editor.said_after(0), "");
}

/* FakeAlarms counts two minutes more for slot 2. */
TEST(days_of_one_alarm_say_when_that_one_rings_and_not_a_sooner_one)
{
    Editor editor(SATURDAY_7_00, { 9, 0, 0, true }, 2);
    editor.alarms.slots[0] = Alarm{ 8, 0, 0, true };
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 50 h 2 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 26 h 2 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 2 h 2 min");
}
#endif /* LIFECYCLE_HOST_TEST */
