#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarms_with_a_full_flash_test.cpp
 * @brief Host tests for alarms when settings.json cannot be written: they ring in their minute, but one from before the
 *        start does not, or it could ring after each crash. It is told as missed instead.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;

int missed_at(WatchWithAClock &watch)
{
    const std::optional<MissedAlarm> missed = watch.ringing().missed();
    return missed ? missed->hour * 100 + missed->minute : -1;
}

}   // namespace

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
    EXPECT_EQ(missed_at(watch), 701);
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

TEST(alarm_with_a_full_flash_rings_in_the_very_minute_a_person_sets)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.store.is_writable = false;
    watch.person_sets({ 2026, 12, 26, 7, 30, 10 });
    EXPECT_TRUE(watch.rings_within(1000));
}

TEST(once_alarm_missed_during_a_restart_with_a_full_flash_is_told_and_rings_the_next_day)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.alarms().write(1, on_days(EVERY_DAY, 7, 2));
    watch.store.is_writable = false;
    watch.restart_after(5 * A_MINUTE);
    EXPECT_FALSE(watch.rings_within(500));
    const std::optional<MissedAlarm> missed = watch.ringing().missed();
    EXPECT_TRUE(missed && missed->slot == 0 && missed->minute == 1 && missed->rings_again == RingsAgain::Tomorrow);
    watch.ringing().missed_was_told();
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    EXPECT_EQ(missed_at(watch), -1);                        /* once, and only the one without days */
    watch.restart_after(1000);
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), 701);                       /* nothing could be saved of it */
    watch.ringing().missed_was_told();
    EXPECT_FALSE(watch.rings_within(23 * AN_HOUR));
    EXPECT_TRUE(watch.rings_within(2 * AN_HOUR));
}

TEST(alarm_missed_during_a_restart_rings_when_only_the_first_writing_fails)
{
    for (const Alarm &alarm : { once(7, 1), on_days(EVERY_DAY, 7, 1) }) {
        WatchWithAClock watch;
        watch.alarms().write(0, alarm);
        watch.store.refuses_next = 1;
        watch.restart_after(5 * A_MINUTE);
        EXPECT_TRUE(watch.rings_within(500));
        EXPECT_EQ(missed_at(watch), -1);
        watch.restart_after(1000);
        EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
        EXPECT_EQ(missed_at(watch), -1);
    }
}

TEST(alarm_that_may_not_ring_late_stays_on_when_only_the_last_writing_works)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.store.refuses_next = 2;
    watch.restart_after(5 * A_MINUTE);
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), 701);
    watch.restart_after(1000);                              /* now there is room: still within the ten minutes */
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(alarm_with_a_full_flash_rings_by_a_clock_that_lost_the_time)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(0, 3));
    watch.store.is_writable = false;
    watch.network_sets({ 2000, 1, 1, 0, 0, 0 });
    EXPECT_TRUE(watch.rings_within(4 * A_MINUTE));
}
#endif /* LIFECYCLE_HOST_TEST */
