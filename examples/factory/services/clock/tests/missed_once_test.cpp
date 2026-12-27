#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  missed_once_test.cpp
 * @brief Host tests for a "Once" alarm that was missed by more than ten minutes: what is told of it, how often, and that it
 *        rings the next day.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;
constexpr uint32_t A_DAY = 24 * AN_HOUR;

/* 701 for 07:01, -1: nothing to tell. */
int missed_at(WatchWithAClock &watch)
{
    const std::optional<MissedAlarm> missed = watch.ringing().missed();
    return missed ? missed->hour * 100 + missed->minute : -1;
}

/* Asleep or off from 7:00 on, with an alarm at 7:01. */
struct WatchThatMissed : WatchWithAClock {
    explicit WatchThatMissed(uint32_t milliseconds = AN_HOUR, const Alarm &alarm = once(7, 1))
    {
        alarms().write(0, alarm);
        restart_after(milliseconds);
        EXPECT_FALSE(rings_within(500));
    }
};

}   // namespace

TEST(once_alarm_missed_by_more_than_ten_minutes_is_told_and_rings_the_next_day)
{
    for (const bool is_off : { false, true }) {
        for (uint32_t minutes = 1; minutes <= 20; minutes++) {
            WatchWithAClock watch;
            watch.alarms().write(0, once(7, 1));
            if (is_off) watch.restart_after(minutes * A_MINUTE);
            else watch.sleep(minutes * A_MINUTE);
            const bool has_rung = watch.rings_within(500);
            EXPECT_EQ(has_rung, minutes <= 11);
            EXPECT_EQ(missed_at(watch), minutes <= 11 ? -1 : 701);
            if (has_rung) continue;
            EXPECT_TRUE(watch.alarms().read(0)->is_on);
            watch.ringing().missed_was_told();
            EXPECT_FALSE(watch.rings_within(A_DAY - 20 * A_MINUTE));
            EXPECT_TRUE(watch.rings_within(20 * A_MINUTE));
            EXPECT_EQ(watch.hour_and_minute(), 701);
        }
    }
}

TEST(alarm_with_days_that_was_missed_is_not_told)
{
    WatchThatMissed watch(AN_HOUR, on_days(EVERY_DAY, 7, 1));
    EXPECT_EQ(missed_at(watch), -1);
    WatchThatMissed switched_off(AN_HOUR, { 7, 1, 0, false });
    EXPECT_EQ(missed_at(switched_off), -1);
}

TEST(missed_alarm_stays_to_tell_until_it_was_told_also_over_restarts)
{
    WatchThatMissed watch;
    watch.rings_within(5 * A_MINUTE);
    EXPECT_EQ(missed_at(watch), 701);
    for (int restart = 0; restart < 3; restart++) {
        watch.restart_after(1000);
        watch.rings_within(500);
        EXPECT_EQ(missed_at(watch), 701);
    }
    watch.ringing().missed_was_told();
    EXPECT_EQ(missed_at(watch), -1);
    watch.ringing().missed_was_told();
    watch.rings_within(5 * A_MINUTE);
    EXPECT_EQ(missed_at(watch), -1);
    watch.restart_after(1000);
    watch.rings_within(5 * A_MINUTE);
    EXPECT_EQ(missed_at(watch), -1);
}

TEST(missed_alarm_stays_to_tell_over_a_restart_after_a_correction_of_the_clock)
{
    WatchThatMissed watch;
    watch.network_sets(local_time_at(watch.rtc.now() - 61));
    watch.rings_within(500);
    EXPECT_EQ(missed_at(watch), 701);
    watch.restart();
    watch.rings_within(500);
    EXPECT_EQ(missed_at(watch), 701);
}

TEST(alarm_missed_for_days_is_told_once_with_the_last_day)
{
    WatchThatMissed watch(3 * A_DAY + AN_HOUR);             /* Tuesday, 8:00 */
    std::optional<MissedAlarm> missed = watch.ringing().missed();
    EXPECT_TRUE(missed && missed->days_ago == 0 && missed->weekday == 2 && missed->rings_again == RingsAgain::Tomorrow);
    watch.ringing().missed_was_told();
    EXPECT_FALSE(watch.ringing().missed().has_value());

    WatchThatMissed before_its_time(3 * A_DAY - AN_HOUR);   /* Tuesday, 6:00 */
    missed = before_its_time.ringing().missed();
    EXPECT_TRUE(missed && missed->days_ago == 1 && missed->weekday == 1 && missed->rings_again == RingsAgain::Today);
}

TEST(alarm_missed_for_days_that_is_due_now_rings_and_is_not_told)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.restart_after(3 * A_DAY + 5 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), -1);
    EXPECT_FALSE(watch.alarms().read(0)->is_on);
}

TEST(what_is_told_of_a_missed_alarm_is_true_when_it_is_told)
{
    WatchThatMissed watch;
    EXPECT_FALSE(watch.rings_within(16 * AN_HOUR + 2 * A_MINUTE));      /* a message was open: it is Sunday now */
    std::optional<MissedAlarm> missed = watch.ringing().missed();
    EXPECT_TRUE(missed && missed->days_ago == 1 && missed->weekday == 6 && missed->rings_again == RingsAgain::Today);
    EXPECT_TRUE(watch.rings_within(8 * AN_HOUR));
    watch.ringing().stop();
    watch.rings_within(17 * AN_HOUR);                                   /* no alarm is on any more */
    missed = watch.ringing().missed();
    EXPECT_TRUE(missed && missed->days_ago == 2 && missed->weekday == 6 && missed->rings_again == RingsAgain::No);
}

TEST(missed_alarm_that_was_changed_is_told_without_a_next_ring)
{
    const std::optional<Alarm> changes[] = { std::nullopt, Alarm{ 7, 1, 0, false }, once(9, 0), once(8, 1), once(7, 2),
                                             on_days(EVERY_DAY, 7, 1) };
    for (const std::optional<Alarm> &change : changes) {
        WatchThatMissed watch;
        if (change) watch.alarms().write(0, *change);
        else watch.alarms().remove(0);
        const std::optional<MissedAlarm> missed = watch.ringing().missed();
        EXPECT_TRUE(missed && missed->hour == 7 && missed->minute == 1 && missed->rings_again == RingsAgain::No);
        watch.ringing().missed_was_told();
        EXPECT_EQ(missed_at(watch), -1);
    }
}

TEST(alarms_missed_at_once_are_told_one_by_one_and_those_of_a_minute_together)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.alarms().write(1, once(7, 10));
    watch.alarms().write(2, once(7, 30));
    watch.alarms().write(3, once(7, 55));
    watch.sleep(AN_HOUR);
    EXPECT_TRUE(watch.rings_within(500));                               /* 7:55 */
    watch.ringing().stop();
    EXPECT_EQ(missed_at(watch), 710);
    watch.ringing().missed_was_told();
    watch.restart();                                                    /* the others are not lost */
    watch.rings_within(500);
    EXPECT_EQ(missed_at(watch), 730);
    watch.ringing().missed_was_told();
    EXPECT_EQ(missed_at(watch), -1);
    watch.restart_after(1000);
    watch.rings_within(A_MINUTE);
    EXPECT_EQ(missed_at(watch), -1);
}

TEST(alarm_the_network_jumped_over_is_told_and_one_a_person_jumped_over_is_not)
{
    WatchWithAClock by_network;
    by_network.alarms().write(0, once(7, 30));
    by_network.network_sets({ 2026, 12, 26, 8, 0, 0 });
    EXPECT_FALSE(by_network.rings_within(500));
    EXPECT_EQ(missed_at(by_network), 730);

    WatchWithAClock by_a_person;
    by_a_person.alarms().write(0, once(7, 30));
    by_a_person.person_sets({ 2026, 12, 26, 8, 0, 0 });
    EXPECT_FALSE(by_a_person.rings_within(500));
    EXPECT_EQ(missed_at(by_a_person), -1);
    by_a_person.restart_after(AN_HOUR);
    EXPECT_FALSE(by_a_person.rings_within(500));
    EXPECT_EQ(missed_at(by_a_person), -1);
}

TEST(alarm_that_was_told_is_not_told_again_when_the_clock_goes_back_to_a_later_minute)
{
    WatchThatMissed watch;                                              /* 8:00 */
    watch.ringing().missed_was_told();
    for (const int back_s : { 1, 61, 30 * 60 }) {
        watch.network_sets(local_time_at(watch.rtc.now() - back_s));
        EXPECT_FALSE(watch.rings_within(A_MINUTE));
        EXPECT_EQ(missed_at(watch), -1);
        EXPECT_FALSE(watch.ringing().untrue_notice().has_value());
        watch.restart();
        EXPECT_FALSE(watch.rings_within(500));
        EXPECT_EQ(missed_at(watch), -1);
    }
}

TEST(alarm_that_was_told_is_told_again_only_after_its_notice_was_taken_back)
{
    for (const bool is_by_a_person : { false, true }) {
        WatchThatMissed watch;
        watch.ringing().missed_was_told();
        if (is_by_a_person) watch.person_sets({ 2026, 12, 26, 6, 0, 0 });
        else watch.network_sets({ 2026, 12, 26, 6, 0, 0 });
        EXPECT_FALSE(watch.rings_within(500));
        EXPECT_EQ(watch.ringing().untrue_notice(), std::optional<size_t>(0));
        watch.ringing().untrue_notice_was_taken_back();
        EXPECT_FALSE(watch.ringing().untrue_notice().has_value());
        watch.network_sets({ 2026, 12, 26, 8, 0, 0 });
        EXPECT_FALSE(watch.rings_within(500));
        EXPECT_EQ(missed_at(watch), 701);
    }
}

TEST(missed_alarm_not_told_yet_is_forgotten_when_its_minute_comes_again)
{
    WatchThatMissed watch;
    watch.network_sets({ 2026, 12, 26, 6, 58, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), -1);
    EXPECT_FALSE(watch.ringing().untrue_notice().has_value());
    EXPECT_TRUE(watch.rings_within(4 * A_MINUTE));
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(notice_is_taken_back_when_the_alarm_was_missed_again_and_the_clock_goes_back_before_both)
{
    WatchThatMissed watch;
    watch.ringing().missed_was_told();
    watch.sleep(A_DAY);                                                 /* a message is open: this one waits */
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), 701);
    watch.network_sets({ 2026, 12, 26, 6, 0, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(watch.ringing().untrue_notice(), std::optional<size_t>(0));
    EXPECT_EQ(missed_at(watch), -1);
}

TEST(only_the_alarm_that_was_told_is_written)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.alarms().write(1, on_days(EVERY_DAY, 7, 2));
    watch.sleep(AN_HOUR);
    EXPECT_FALSE(watch.rings_within(500));
    const int writes = watch.store.writes;
    watch.ringing().missed_was_told();
    EXPECT_EQ(watch.store.writes, writes + 1);
}

TEST(missed_alarm_is_told_when_its_flash_is_full)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.store.is_writable = false;
    watch.sleep(AN_HOUR);
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), 701);
    watch.ringing().missed_was_told();
    watch.rings_within(5 * A_MINUTE);
    EXPECT_EQ(missed_at(watch), -1);
}
#endif /* LIFECYCLE_HOST_TEST */
