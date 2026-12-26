#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  snooze_countdown_test.cpp
 * @brief Host tests for the snooze, and for an alarm that is changed while it rings or snoozes.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

struct SnoozingWatch : WatchWithAClock {
    explicit SnoozingWatch(uint32_t milliseconds = 5000) : WatchWithAClock(SATURDAY_7_00, milliseconds)
    {
        alarms().write(2, once(7, 1));
        EXPECT_TRUE(rings_within(A_MINUTE_OR_SO));
        EXPECT_TRUE(ringing().snooze());
    }
};

}   // namespace

TEST(snooze_rings_after_nine_minutes_with_the_time_of_its_alarm)
{
    SnoozingWatch watch;
    const std::optional<Snooze> snooze = watch.alarms().snoozed();
    EXPECT_TRUE(snooze && snooze->slot == 2 && snooze->hour == 7 && snooze->minute == 1);
    EXPECT_EQ(snooze->left_ms, 9 * A_MINUTE);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 9 * A_MINUTE + 1);
    EXPECT_FALSE(watch.rings_within(9 * A_MINUTE - 250));
    EXPECT_TRUE(watch.rings_within(250));
    EXPECT_EQ(watch.hour_and_minute(), 701);
    EXPECT_FALSE(watch.alarms().snoozed().has_value());
    EXPECT_TRUE(watch.ringing().snooze());
    EXPECT_TRUE(watch.rings_within(9 * A_MINUTE));
}

TEST(snooze_can_be_cancelled)
{
    SnoozingWatch watch;
    watch.alarms().cancel_snooze();
    watch.alarms().cancel_snooze();
    EXPECT_FALSE(watch.alarms().snoozed().has_value());
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    EXPECT_FALSE(watch.rings_within(10 * A_MINUTE));
}

TEST(snooze_of_a_second_alarm_takes_the_place_of_the_first)
{
    SnoozingWatch watch;
    watch.alarms().write(0, once(7, 3));
    EXPECT_TRUE(watch.rings_within(2 * A_MINUTE_OR_SO));
    EXPECT_TRUE(watch.ringing().snooze());
    EXPECT_EQ(watch.alarms().snoozed()->minute, 3);
    EXPECT_TRUE(watch.rings_within(9 * A_MINUTE));
    EXPECT_EQ(watch.hour_and_minute(), 703);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(snooze_goes_on_over_the_wrap_and_when_the_clock_is_set)
{
    SnoozingWatch watch(UINT32_MAX - 3 * A_MINUTE);
    watch.network_sets({ 2026, 12, 27, 7, 0, 0 });
    watch.person_sets({ 2026, 12, 20, 7, 0, 0 });
    EXPECT_FALSE(watch.rings_within(9 * A_MINUTE - 250));
    EXPECT_TRUE(watch.rings_within(250));
}

TEST(snooze_missed_asleep_rings_however_late)
{
    SnoozingWatch watch;
    watch.sleep(3 * AN_HOUR);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 1u);
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(snooze_rings_with_the_old_time_when_its_alarm_is_changed_or_deleted)
{
    SnoozingWatch watch;
    watch.alarms().write(2, once(9, 0));
    EXPECT_EQ(watch.alarms().snoozed()->minute, 1);
    watch.alarms().remove(2);
    EXPECT_TRUE(watch.rings_within(9 * A_MINUTE));
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(alarm_changed_or_deleted_while_it_rings_goes_on_ringing)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.alarms().write(0, once(7, 2));
    EXPECT_EQ(watch.hour_and_minute(), 701);
    watch.ringing().stop();
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_EQ(watch.hour_and_minute(), 702);
    watch.alarms().remove(0);
    EXPECT_EQ(watch.hour_and_minute(), 702);
    EXPECT_TRUE(watch.ringing().snooze());
    EXPECT_FALSE(watch.alarms().read(0).has_value());
}
#endif /* LIFECYCLE_HOST_TEST */
