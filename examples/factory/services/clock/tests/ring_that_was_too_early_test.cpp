#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  ring_that_was_too_early_test.cpp
 * @brief Host tests for a "Once" alarm that rang late at the start, by a clock that was ahead: it comes on again when the
 *        clock is set back before its minute, and not when a person decided otherwise or the ring was right.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr LocalTime HALF_PAST_SEVEN = { 2026, 12, 26, 7, 30, 0 };

/* Its alarm of 8:00, saved at 7:00, rings at once: the clock says 8:05. */
struct WatchThatRangTooEarly : WatchWithAClock {
    WatchThatRangTooEarly()
    {
        alarms().write(0, once(8, 0));
        stop();
        rtc.set({ 2026, 12, 26, 8, 5, 0 });
        start();
        EXPECT_TRUE(rings_within(500));
        ringing().stop();
        EXPECT_FALSE(rings_within(3 * A_MINUTE));
        EXPECT_FALSE(is_on());
    }

    bool is_on() { return alarms().read(0) && alarms().read(0)->is_on; }

    /* From 7:30 on, or a little later. */
    void expect_ring_at_eight()
    {
        EXPECT_FALSE(rings_within(500));
        EXPECT_TRUE(is_on());
        EXPECT_FALSE(rings_within(28 * A_MINUTE));
        EXPECT_TRUE(rings_within(3 * A_MINUTE));
        EXPECT_EQ(hour_and_minute(), 800);
        ringing().stop();
        EXPECT_FALSE(is_on());
        EXPECT_FALSE(rings_within(AN_HOUR));
    }

    void expect_no_ring()
    {
        EXPECT_FALSE(rings_within(2 * AN_HOUR));
        EXPECT_FALSE(ringing().missed().has_value());
    }
};

}   // namespace

TEST(once_alarm_that_rang_by_a_clock_ahead_at_the_start_still_rings_at_its_real_time)
{
    WatchThatRangTooEarly watch;
    watch.network_sets(HALF_PAST_SEVEN);
    watch.expect_ring_at_eight();
}

TEST(alarm_that_rang_too_early_comes_on_again_also_after_more_restarts)
{
    WatchThatRangTooEarly before_network_time;
    for (int restart = 0; restart < 3; restart++) {
        before_network_time.restart_after(1000);
        EXPECT_FALSE(before_network_time.rings_within(A_MINUTE));
    }
    before_network_time.network_sets(HALF_PAST_SEVEN);
    before_network_time.expect_ring_at_eight();

    WatchThatRangTooEarly after_it;
    after_it.network_sets(HALF_PAST_SEVEN);
    after_it.rings_within(500);
    after_it.restart();
    after_it.expect_ring_at_eight();
}

TEST(alarm_that_rang_too_early_comes_on_again_when_the_rtc_lost_its_power_after_that)
{
    WatchThatRangTooEarly watch;
    watch.stop();
    watch.rtc.set({ 2000, 1, 1, 0, 0, 0 });
    watch.start();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    watch.network_sets(HALF_PAST_SEVEN);
    watch.expect_ring_at_eight();
}

/* Network Time comes while it still rings, and the watch restarts before anybody answers. */
TEST(alarm_that_rings_too_early_rings_at_its_real_time_also_when_the_watch_restarts_meanwhile)
{
    for (const Alarm &alarm : { once(8, 0), on_days(0x7F, 8, 0) }) {
        for (const uint32_t rings_on_ms : { 500u, 10 * 1000u, 50 * 1000u }) {
            WatchWithAClock watch;
            watch.alarms().write(0, alarm);
            watch.stop();
            watch.rtc.set({ 2026, 12, 26, 8, 5, 0 });
            watch.start();
            EXPECT_TRUE(watch.rings_within(500));
            watch.network_sets({ 2026, 12, 26, 7, 5, 0 });
            for (uint32_t passed = 0; passed < rings_on_ms; passed += 250) EXPECT_TRUE(watch.rings_within(250));
            watch.restart_after(3000);
            EXPECT_FALSE(watch.rings_within(53 * A_MINUTE));
            EXPECT_TRUE(watch.rings_within(3 * A_MINUTE));
        }
    }
}

/* It started with a clock that was behind, so that the ring was too early shows when that is set forward. */
struct WatchSetForwardToHalfPastSeven : WatchThatRangTooEarly {
    WatchSetForwardToHalfPastSeven()
    {
        stop();
        rtc.set({ 2026, 12, 26, 6, 0, 0 });
        start();
        EXPECT_FALSE(rings_within(A_MINUTE));
        EXPECT_FALSE(is_on());
        network_sets(HALF_PAST_SEVEN);
        EXPECT_FALSE(rings_within(500));
        EXPECT_TRUE(is_on());
    }
};

TEST(alarm_that_rang_too_early_comes_on_again_also_when_the_clock_is_set_forward)
{
    WatchSetForwardToHalfPastSeven watch;
    watch.expect_ring_at_eight();

    WatchSetForwardToHalfPastSeven jumped_over;
    jumped_over.network_sets({ 2026, 12, 26, 8, 3, 0 });
    EXPECT_TRUE(jumped_over.rings_within(500));

    WatchSetForwardToHalfPastSeven was_off;
    was_off.restart_after(35 * A_MINUTE);
    EXPECT_TRUE(was_off.rings_within(500));
}

TEST(alarm_comes_on_again_with_one_writing)
{
    WatchThatRangTooEarly watch;
    const int writes = watch.store.writes;
    watch.network_sets(HALF_PAST_SEVEN);
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
    EXPECT_EQ(watch.store.writes, writes + 1);
}

/* 8:00 is not over a minute before it, but it is within it. */
TEST(alarm_that_rang_too_early_comes_on_again_only_for_a_minute_that_is_still_to_come)
{
    WatchThatRangTooEarly before_it;
    before_it.network_sets({ 2026, 12, 26, 7, 59, 10 });
    EXPECT_TRUE(before_it.rings_within(A_MINUTE));

    WatchThatRangTooEarly within_it;
    within_it.network_sets({ 2026, 12, 26, 8, 0, 10 });
    within_it.expect_no_ring();
}

/* The ring was right: only for two minutes the clock was not. That it is on again then is accepted. */
TEST(alarm_that_came_on_again_rings_the_next_day_when_the_clock_was_right_at_its_ring)
{
    WatchThatRangTooEarly watch;
    watch.network_sets(HALF_PAST_SEVEN);
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
    watch.network_sets({ 2026, 12, 26, 8, 10, 0 });
    EXPECT_FALSE(watch.rings_within(23 * AN_HOUR));
    EXPECT_TRUE(watch.is_on());
    EXPECT_TRUE(watch.rings_within(AN_HOUR));
    EXPECT_FALSE(watch.is_on());
}

TEST(alarm_that_rang_late_stays_off_when_the_rtc_loses_the_time)
{
    WatchThatRangTooEarly watch;
    watch.network_sets({ 2000, 1, 1, 0, 0, 0 });
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    watch.network_sets({ 2026, 12, 26, 8, 12, 0 });
    watch.expect_no_ring();
    EXPECT_FALSE(watch.is_on());
}

TEST(alarm_that_is_off_with_a_damaged_minute_in_the_file_stays_off)
{
    for (const LocalMinute damaged : { INT32_MIN, -1, 1 }) {
        WatchWithAClock watch;
        watch.store.alarms[0] = Alarm{ 8, 0, 0, false };
        watch.store.minutes[0] = damaged;
        watch.restart();
        watch.rings_within(500);
        watch.network_sets({ 2026, 12, 26, 6, 0, 0 });
        EXPECT_FALSE(watch.rings_within(3 * AN_HOUR));
        EXPECT_FALSE(watch.alarms().read(0)->is_on);
    }
}

TEST(alarm_that_came_on_again_wakes_the_watch)
{
    WatchThatRangTooEarly watch;
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    watch.network_sets(HALF_PAST_SEVEN);
    const uint32_t wake_ms = watch.ringing().next_wake_ms();
    EXPECT_TRUE(wake_ms > 29 * A_MINUTE && wake_ms <= 31 * A_MINUTE);
}

TEST(alarm_a_person_changed_after_its_early_ring_stays_as_it_is)
{
    for (const bool restarts : { false, true }) {
        WatchThatRangTooEarly switched_off;
        switched_off.alarms().write(0, { 8, 0, 0, false });
        if (restarts) switched_off.restart();
        switched_off.network_sets(HALF_PAST_SEVEN);
        switched_off.expect_no_ring();

        WatchThatRangTooEarly deleted;
        deleted.alarms().remove(0);
        if (restarts) deleted.restart();
        deleted.network_sets(HALF_PAST_SEVEN);
        deleted.expect_no_ring();
        EXPECT_FALSE(deleted.alarms().read(0).has_value());

        WatchThatRangTooEarly changed;
        changed.alarms().write(0, once(11, 0));
        if (restarts) changed.restart();
        changed.network_sets(HALF_PAST_SEVEN);
        changed.expect_no_ring();
        EXPECT_EQ(int(changed.alarms().read(0)->hour), 11);
    }
}

TEST(alarm_that_rang_stays_off_when_a_person_sets_the_clock_back)
{
    WatchThatRangTooEarly watch;
    watch.person_sets(HALF_PAST_SEVEN);
    watch.expect_no_ring();
    EXPECT_FALSE(watch.is_on());
    watch.network_sets(HALF_PAST_SEVEN);                    /* what the person set stays decided */
    watch.expect_no_ring();
    EXPECT_FALSE(watch.is_on());
}

/* Late by five minutes, and then the clock goes back a little: to after its minute, or over it soon after the ring. */
TEST(alarm_that_rang_late_stays_off_after_a_small_correction)
{
    for (const int back_s : { 1, 61, 4 * 60 }) {
        for (const bool restarts : { false, true }) {
            WatchWithAClock watch;
            watch.alarms().write(0, once(7, 1));
            watch.restart_after(5 * A_MINUTE);
            EXPECT_TRUE(watch.rings_within(500));
            watch.ringing().stop();
            if (restarts) watch.restart();
            watch.rings_within(500);
            watch.network_sets(local_time_at(watch.rtc.now() - back_s));
            EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
            EXPECT_FALSE(watch.alarms().read(0)->is_on);
        }
    }
}

TEST(alarm_that_rang_right_at_the_start_stays_off_after_a_correction_over_its_minute)
{
    for (const bool restarts : { false, true }) {
        WatchWithAClock watch({ 2026, 12, 26, 7, 0, 30 });
        watch.alarms().write(0, once(7, 1));
        watch.restart_after(35 * 1000);
        EXPECT_TRUE(watch.rings_within(500));
        watch.ringing().stop();
        if (restarts) watch.restart();
        watch.rings_within(500);
        watch.network_sets({ 2026, 12, 26, 7, 0, 10 });
        EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    }
}

/* The clock was right when it rang: as ever, "Once" is over then. */
TEST(once_alarm_that_rang_while_the_watch_ran_stays_off_when_the_clock_goes_back)
{
    for (const bool restarts : { false, true }) {
        WatchWithAClock watch;
        watch.alarms().write(0, once(7, 1));
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
        watch.ringing().stop();
        watch.rings_within(10 * A_MINUTE);
        if (restarts) watch.restart();
        watch.rings_within(500);
        watch.network_sets({ 2026, 12, 26, 6, 30, 0 });
        EXPECT_FALSE(watch.rings_within(2 * AN_HOUR));
        EXPECT_FALSE(watch.alarms().read(0)->is_on);
    }
}

/* The clock is behind now, and the ring was right. */
TEST(alarm_that_rang_late_stays_off_at_a_start_with_a_clock_that_is_behind)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.restart_after(5 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
    watch.stop();
    watch.rtc.set({ 2026, 12, 26, 6, 0, 0 });
    watch.start();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    watch.network_sets({ 2026, 12, 26, 7, 8, 0 });
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    EXPECT_FALSE(watch.alarms().read(0)->is_on);
}
#endif /* LIFECYCLE_HOST_TEST */
