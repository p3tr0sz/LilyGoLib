#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  days_and_next_ring_test.cpp
 * @brief What is said after each change of the days, with the alarms of the watch and a calendar: today, tomorrow, over
 *        midnight, and "Once" again.
 */
#include "apps/alarm/application/alarm_editing.h"
#include "apps/alarm/domain/time_words.h"
#include "services/clock/tests/fake_clock_parts.h"
#include "tools/host_test.h"

#include <string>

using namespace alarms;

namespace {

struct Editor {
    Editor(const LocalTime &now, const Alarm &alarm) : watch(now) { watch.alarms().write(0, alarm); }

    std::string said_after(uint8_t days)
    {
        const Change change = editing.set_days(0, days);
        EXPECT_TRUE(change.is_saved);
        if (!change.rings_in_s) return "";
        RingsInText text;
        write_rings_in(*change.rings_in_s, text);
        return text;
    }

    WatchWithAClock watch;
    AlarmEditing editing{ watch.alarms(), [] { return std::optional<int64_t>(); } };
};

}   // namespace

/* It is Saturday, 7:00. */
TEST(days_of_an_alarm_later_today_say_today_tomorrow_or_the_day_that_is_next)
{
    Editor editor(SATURDAY_7_00, once(9, 0));
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 50 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 26 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS | SATURDAYS), "Rings in 2 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS | SUNDAYS), "Rings in 26 h 0 min");
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 50 h 0 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 2 h 0 min");
}

TEST(days_of_an_alarm_whose_time_is_over_today_say_next_week_and_without_the_last_one_tomorrow)
{
    Editor editor(SATURDAY_7_00, once(6, 0));
    EXPECT_EQ(editor.said_after(SATURDAYS), "Rings in 167 h 0 min");
    EXPECT_EQ(editor.said_after(0), "Rings in 23 h 0 min");
}

TEST(days_changed_before_and_after_midnight_count_from_the_time_of_each_change)
{
    Editor editor({ 2026, 12, 26, 23, 59, 0 }, once(0, 30));
    EXPECT_EQ(editor.said_after(SUNDAYS), "Rings in 31 min");
    EXPECT_EQ(editor.said_after(MONDAYS), "Rings in 24 h 31 min");
    EXPECT_FALSE(editor.watch.rings_within(2 * A_MINUTE));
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
#endif /* LIFECYCLE_HOST_TEST */
