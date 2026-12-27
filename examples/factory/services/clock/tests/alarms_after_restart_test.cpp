#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarms_after_restart_test.cpp
 * @brief Host tests for alarms whose minute passes while the watch restarts or is off, for those that rang before it, and
 *        for what settings.json holds and how often it is written.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;
constexpr LocalTime SATURDAY_7_05 = { 2026, 12, 26, 7, 5, 0 };

LocalMinute minute_at(int day, int hour, int minute)
{
    return minute_of(second_of({ 2026, 12, day, hour, minute, 0 }));
}

/* Saved at 7:00, off until so many minutes later. */
bool rings_after_being_off(const Alarm &alarm, uint32_t minutes)
{
    WatchWithAClock watch;
    watch.alarms().write(0, alarm);
    watch.restart_after(minutes * A_MINUTE);
    return watch.rings_within(500);
}

/* Off from 7:00 to 7:05, over its alarm of 7:01, with this minute in the file. */
struct WatchWithSaved : WatchWithAClock {
    explicit WatchWithSaved(const std::optional<LocalMinute> &counts_after)
    {
        alarms().write(0, once(7, 1));
        stop();
        store.minutes[0] = counts_after;
        sleep(5 * A_MINUTE);
        start();
    }
};

}   // namespace

TEST(alarm_missed_during_a_restart_rings_up_to_ten_minutes_late)
{
    for (const Alarm &alarm : { once(7, 1), on_days(SATURDAYS, 7, 1) }) {
        for (uint32_t minutes = 0; minutes <= 20; minutes++) {
            EXPECT_EQ(rings_after_being_off(alarm, minutes), minutes >= 1 && minutes <= 11);
        }
    }
}

TEST(alarm_rings_when_the_watch_restarts_within_its_minute_and_it_has_not_rung)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 0, 50 });
    watch.alarms().write(0, once(7, 1));
    watch.restart_after(20 * 1000);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(alarm_that_rang_does_not_ring_again_after_a_restart)
{
    for (const Alarm &alarm : { once(7, 1), on_days(EVERY_DAY, 7, 1) }) {
        for (const uint32_t milliseconds : { 0u, 10 * 1000u, 3 * A_MINUTE, 15 * A_MINUTE }) {
            WatchWithAClock watch;
            watch.alarms().write(0, alarm);
            EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
            watch.restart_after(milliseconds);              /* while it rings */
            EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
            EXPECT_FALSE(watch.ringing().missed().has_value());
        }
    }
}

TEST(alarm_that_rang_late_after_a_restart_does_not_ring_after_the_next_one)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    watch.restart_after(4 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
    watch.restart_after(1000);
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(alarm_that_waited_behind_another_ring_rings_after_the_restart)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.alarms().write(1, once(7, 2));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.rings_within(0);
    fake_ms() += 59 * 1000;
    watch.ringing().tick();
    watch.restart_after(30 * 1000);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 702);
}

TEST(alarms_missed_during_a_restart_ring_one_after_the_other)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 5));
    watch.alarms().write(1, on_days(SATURDAYS, 7, 3));
    watch.alarms().write(2, once(7, 3));
    watch.restart_after(8 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 703);
    watch.ringing().stop();
    EXPECT_EQ(watch.hour_and_minute(), 705);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_of_older_firmware_does_not_ring_for_the_past_but_counts_from_the_first_look_on)
{
    WatchWithSaved watch(std::nullopt);
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_FALSE(watch.ringing().missed().has_value());
    watch.alarms().write(1, once(7, 10));
    watch.store.minutes[1] = std::nullopt;
    watch.restart();
    watch.rings_within(500);
    watch.restart_after(6 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 710);
}

TEST(alarm_with_a_damaged_minute_in_the_file_does_not_ring_for_the_past)
{
    for (const LocalMinute damaged : { INT32_MIN, -1, 1, minute_at(26, 7, 0) - 400 * MINUTES_A_DAY, minute_at(26, 7, 8),
                                       minute_at(31, 0, 0), INT32_MAX }) {
        WatchWithSaved watch(damaged);
        EXPECT_FALSE(watch.rings_within(A_MINUTE));
        EXPECT_FALSE(watch.ringing().missed().has_value());
        EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(23 * 3600 + 55 * 60));
        EXPECT_TRUE(watch.ringing().next_wake_ms() > 23 * AN_HOUR);
        watch.restart_after(23 * AN_HOUR + 57 * A_MINUTE);  /* the file was put right */
        EXPECT_TRUE(watch.rings_within(500));
    }
}

TEST(clock_that_a_person_set_leaves_nothing_to_ring_after_a_restart)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.person_sets({ 2026, 12, 26, 7, 32, 0 });
    watch.restart_after(1000);                              /* before anybody looked */
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    EXPECT_FALSE(watch.ringing().missed().has_value());

    WatchWithAClock within_the_minute;
    within_the_minute.alarms().write(0, once(7, 30));
    within_the_minute.person_sets({ 2026, 12, 26, 7, 30, 10 });
    within_the_minute.restart_after(1000);
    EXPECT_TRUE(within_the_minute.rings_within(500));
}

TEST(small_correction_of_the_clock_after_a_ring_and_a_restart_do_not_repeat_it)
{
    for (const int seconds : { 1, 5, 59 }) {
        WatchWithAClock watch;
        watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
        watch.ringing().stop();
        watch.network_sets(local_time_at(watch.rtc.now() - seconds));
        watch.rings_within(500);
        watch.restart();
        EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));

        WatchWithAClock corrected_later;                    /* the same after the start */
        corrected_later.alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(corrected_later.rings_within(A_MINUTE_OR_SO));
        corrected_later.restart();
        corrected_later.rings_within(500);
        corrected_later.network_sets(local_time_at(corrected_later.rtc.now() - seconds));
        EXPECT_FALSE(corrected_later.rings_within(20 * A_MINUTE));
    }
}

TEST(clock_set_back_by_an_hour_repeats_a_ring_also_over_a_restart)
{
    for (const bool is_set_before_the_restart : { true, false }) {
        WatchWithAClock watch;
        watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
        watch.ringing().stop();
        watch.rings_within(3 * A_MINUTE);
        const LocalTime an_hour_ago = local_time_at(watch.rtc.now() - 3600);
        if (is_set_before_the_restart) watch.network_sets(an_hour_ago);
        watch.rings_within(500);
        watch.restart();
        watch.rings_within(500);
        if (!is_set_before_the_restart) watch.network_sets(an_hour_ago);
        EXPECT_FALSE(watch.rings_within(55 * A_MINUTE));
        EXPECT_TRUE(watch.rings_within(3 * A_MINUTE));
        EXPECT_EQ(watch.hour_and_minute(), 701);
    }
}

TEST(clock_set_forward_by_an_hour_after_a_restart_does_not_repeat_a_ring)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.restart_after(1000);
    watch.rings_within(500);
    watch.network_sets(local_time_at(watch.rtc.now() + 3600));
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    EXPECT_FALSE(watch.ringing().missed().has_value());
}

TEST(alarm_with_a_full_flash_rings_in_its_minute_but_not_late_after_a_restart)
{
    for (const Alarm &alarm : { once(7, 1), on_days(EVERY_DAY, 7, 1) }) {
        WatchWithAClock watch;
        watch.alarms().write(0, alarm);
        watch.store.is_writable = false;
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
        for (int crash = 0; crash < 3; crash++) {
            watch.restart_after(5000);
            EXPECT_FALSE(watch.rings_within(5000));
        }
        EXPECT_TRUE(watch.alarms().read(0)->is_on);
        EXPECT_FALSE(watch.rings_within(23 * AN_HOUR));
        EXPECT_TRUE(watch.rings_within(2 * AN_HOUR));       /* the next day, in its minute again */
    }
}

TEST(alarm_with_a_full_flash_rings_in_its_minute_also_after_the_clock_went_back)
{
    WatchWithAClock by_network;
    by_network.alarms().write(0, once(7, 30));
    by_network.network_sets({ 2026, 12, 26, 9, 0, 0 });
    by_network.rings_within(500);
    by_network.store.is_writable = false;
    by_network.network_sets({ 2026, 12, 26, 7, 30, 20 });
    EXPECT_TRUE(by_network.rings_within(500));

    WatchWithAClock by_a_person;
    by_a_person.alarms().write(0, once(6, 30));
    by_a_person.store.is_writable = false;
    by_a_person.person_sets({ 2026, 12, 26, 6, 29, 0 });
    EXPECT_TRUE(by_a_person.rings_within(A_MINUTE_OR_SO));
}

TEST(late_alarm_with_a_full_flash_does_not_ring_after_a_clock_that_was_wrong_since_the_start)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.stop();
    watch.rtc.set({ 2026, 12, 26, 9, 0, 0 });
    watch.start();
    watch.rings_within(500);
    watch.store.is_writable = false;
    watch.network_sets({ 2026, 12, 26, 7, 1, 30 });
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_TRUE(watch.alarms().read(0)->is_on);
    watch.alarms().write(1, once(7, 10));                   /* from now on every minute comes while the watch runs */
    EXPECT_TRUE(watch.rings_within(8 * A_MINUTE));
}

TEST(alarm_that_could_not_be_saved_when_it_rang_rings_a_second_time_once_the_flash_has_room)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    watch.store.is_writable = false;
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.store.is_writable = true;
    watch.restart_after(5000);
    EXPECT_TRUE(watch.rings_within(500));
    watch.restart_after(5000);
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(alarm_file_is_written_with_the_alarm_and_at_the_ring_and_not_in_between)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    watch.alarms().write(1, once(9, 0));
    EXPECT_EQ(watch.store.writes, 2);
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_EQ(watch.store.writes, 3);
    EXPECT_EQ(watch.store.minutes[0], std::optional<LocalMinute>(minute_at(26, 7, 1)));
    watch.ringing().stop();
    watch.rings_within(AN_HOUR);
    watch.network_sets(local_time_at(watch.rtc.now() - 60));        /* over no alarm */
    watch.rings_within(1000);
    watch.network_sets(local_time_at(watch.rtc.now() + 60));
    watch.rings_within(1000);
    watch.restart();
    watch.rings_within(A_MINUTE);
    watch.alarms().rings_in_s(0);
    watch.ringing().next_wake_ms();
    EXPECT_EQ(watch.store.writes, 3);
    EXPECT_TRUE(watch.rings_within(AN_HOUR));
    EXPECT_EQ(watch.store.writes, 4);
}

TEST(alarm_that_is_off_is_not_written)
{
    WatchWithAClock watch;
    watch.store.alarms[0] = Alarm{ 7, 30, 0, false };
    watch.alarms().write(1, once(9, 0));
    watch.restart();
    watch.rings_within(500);
    watch.person_sets(SATURDAY_7_05);
    watch.rings_within(500);
    EXPECT_EQ(watch.store.writes, 1);
    EXPECT_FALSE(watch.store.minutes[0].has_value());
}
#endif /* LIFECYCLE_HOST_TEST */
