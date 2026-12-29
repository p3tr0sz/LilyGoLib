#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  switched_on_by_hand_test.cpp
 * @brief Host tests for a "Once" alarm that is off, or has just rung, and is switched on, as apps/alarm/ does it also when
 *        its time is picked: it is on until it rings, and rings when rings_in_s() said, whatever its minute does meanwhile.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr LocalTime SATURDAY_7_01 = { 2026, 12, 26, 7, 1, 0 }, SATURDAY_7_08 = { 2026, 12, 26, 7, 8, 0 },
                    SATURDAY_8_00 = { 2026, 12, 26, 8, 0, 0 };
constexpr uint32_t A_DAY_S = 24 * 60 * 60;

/* 7:00, and one alarm of 7:02 that rings once. */
struct AlarmOfTwoPastSeven : WatchWithAClock {
    explicit AlarmOfTwoPastSeven(bool is_on)
    {
        alarms().write(0, { 7, 2, 0, is_on });
    }

    bool is_on() { return alarms().read(0)->is_on; }
    /* In how many seconds it rings then. */
    uint32_t switch_on()
    {
        EXPECT_TRUE(alarms().write(0, once(7, 2)));
        const std::optional<uint32_t> rings_in_s = alarms().rings_in_s(0);
        EXPECT_TRUE(rings_in_s.has_value());
        return rings_in_s.value_or(1);
    }

    void rings_and_is_stopped()
    {
        EXPECT_TRUE(rings_within(2 * A_MINUTE_OR_SO));
        ringing().stop();
        EXPECT_FALSE(is_on());
    }

    /* To the second that was said, and to one more, as the RTC tells whole seconds. */
    void expect_ring_in(uint32_t seconds)
    {
        EXPECT_TRUE(is_on());
        EXPECT_FALSE(rings_within((seconds - 1) * 1000));
        EXPECT_TRUE(is_on());
        EXPECT_TRUE(rings_within(3000));
        EXPECT_EQ(hour_and_minute(), 702);
        ringing().stop();
        EXPECT_FALSE(is_on());
    }
};

}   // namespace

/* It is off, and the wheels with its time are open from 7:00 on. */
TEST(alarm_switched_on_before_in_or_after_its_minute_is_on_and_rings_when_it_says)
{
    for (uint32_t open_for_ms = 0; open_for_ms <= 5 * A_MINUTE; open_for_ms += 10 * 1000) {
        AlarmOfTwoPastSeven watch(false);
        EXPECT_FALSE(watch.rings_within(open_for_ms));
        const uint32_t rings_in_s = watch.switch_on();
        const bool is_for_today = open_for_ms < 2 * A_MINUTE;
        EXPECT_EQ(rings_in_s < A_DAY_S / 2, is_for_today);
        watch.expect_ring_in(rings_in_s);
    }
}

TEST(alarm_switched_on_after_its_ring_is_on_for_the_next_day)
{
    for (const uint32_t after_the_ring_ms : { 0u, 20000u, 3 * A_MINUTE }) {
        AlarmOfTwoPastSeven watch(true);
        watch.rings_and_is_stopped();
        EXPECT_FALSE(watch.rings_within(after_the_ring_ms));
        const uint32_t rings_in_s = watch.switch_on();
        EXPECT_TRUE(rings_in_s > A_DAY_S / 2);
        watch.expect_ring_in(rings_in_s);
    }
}

TEST(alarm_switched_on_after_its_minute_was_skipped_rings_the_next_day)
{
    AlarmOfTwoPastSeven jumped(false);
    jumped.network_sets(SATURDAY_7_08);
    EXPECT_FALSE(jumped.rings_within(1000));
    jumped.expect_ring_in(jumped.switch_on());

    AlarmOfTwoPastSeven slept(false);
    slept.sleep(20 * A_MINUTE);
    slept.expect_ring_in(slept.switch_on());
}

TEST(alarm_whose_minute_is_skipped_once_it_was_switched_on_rings_late_or_stays_on)
{
    AlarmOfTwoPastSeven slept(false);
    slept.switch_on();
    slept.sleep(8 * A_MINUTE);
    EXPECT_TRUE(slept.rings_within(1000));

    AlarmOfTwoPastSeven jumped(false);
    jumped.switch_on();
    jumped.network_sets(SATURDAY_7_08);
    EXPECT_TRUE(jumped.rings_within(1000));

    AlarmOfTwoPastSeven too_far(false);
    too_far.switch_on();
    too_far.network_sets(SATURDAY_8_00);
    EXPECT_FALSE(too_far.rings_within(1000));
    EXPECT_TRUE(too_far.ringing().missed().has_value());
    EXPECT_TRUE(too_far.is_on());
    EXPECT_FALSE(too_far.rings_within(23 * AN_HOUR));
    EXPECT_TRUE(too_far.rings_within(3 * A_MINUTE));
}

/* The rule of clock.h: a minute that comes again rings again, but not within two minutes of the first ring. */
TEST(alarm_that_is_switched_on_after_its_ring_goes_off_only_with_another_ring_when_the_clock_goes_back)
{
    AlarmOfTwoPastSeven at_once(true);
    at_once.rings_and_is_stopped();
    at_once.switch_on();
    at_once.network_sets(SATURDAY_7_01);
    EXPECT_FALSE(at_once.rings_within(AN_HOUR));
    EXPECT_TRUE(at_once.is_on());

    AlarmOfTwoPastSeven later(true);
    later.rings_and_is_stopped();
    later.switch_on();
    EXPECT_FALSE(later.rings_within(10 * A_MINUTE));
    later.network_sets(SATURDAY_7_01);
    EXPECT_TRUE(later.is_on());
    EXPECT_TRUE(later.rings_within(2 * A_MINUTE));
    EXPECT_FALSE(later.is_on());
}

TEST(alarm_that_was_switched_on_is_on_and_rings_after_a_restart)
{
    AlarmOfTwoPastSeven watch(true);
    watch.rings_and_is_stopped();
    const uint32_t rings_in_s = watch.switch_on();
    watch.restart();
    watch.expect_ring_in(rings_in_s);
}
#endif /* LIFECYCLE_HOST_TEST */
