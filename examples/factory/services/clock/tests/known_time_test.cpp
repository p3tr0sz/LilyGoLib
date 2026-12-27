#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  known_time_test.cpp
 * @brief Host tests for how seldom the RTC is read, and for one that does not answer.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

struct Time {
    explicit Time(const LocalTime &time = SATURDAY_7_00)
    {
        fake_ms() = 1000;
        rtc.set(time);
        clock.emplace(read_fake_ms);
        known.emplace(rtc, *clock);
    }

    /* Looks every 250 ms; the readings of the RTC. */
    int readings_in(uint32_t milliseconds)
    {
        const int before = rtc.readings;
        for (uint32_t passed = 0; passed < milliseconds; passed += 250) {
            fake_ms() += 250;
            known->read_if_minute_may_have_changed();
        }
        return rtc.readings - before;
    }

    FakeRtc rtc;
    std::optional<LongClock> clock;
    std::optional<KnownTime> known;
};

}   // namespace

TEST(clock_reads_the_rtc_once_a_minute)
{
    Time time({ 2026, 12, 26, 7, 0, 10 });
    EXPECT_EQ(time.readings_in(500), 2);                /* the first answer needs one that agrees */
    EXPECT_EQ(time.readings_in(49 * 1000), 0);
    EXPECT_EQ(time.readings_in(1000), 1);
    EXPECT_EQ(time.readings_in(AN_HOUR), 60);
}

TEST(clock_reads_the_rtc_again_after_sleep_and_when_somebody_set_it)
{
    Time time;
    time.readings_in(1000);
    fake_ms() += 5000;
    EXPECT_TRUE(time.known->read_if_minute_may_have_changed().has_value());
    EXPECT_FALSE(time.known->read_if_minute_may_have_changed().has_value());
    time.known->look_again_soon();
    EXPECT_TRUE(time.known->read_if_minute_may_have_changed().has_value());
    EXPECT_EQ(time.readings_in(1000), 0);
}

TEST(clock_set_while_the_rtc_is_read_is_read_again)
{
    Time time;
    time.readings_in(1000);
    time.rtc.during_reading = [&time] {
        time.rtc.set({ 2026, 12, 26, 9, 0, 0 });
        time.known->look_again_soon();
    };
    time.known->look_again_soon();
    EXPECT_EQ(time.known->read_if_minute_may_have_changed(), second_of(SATURDAY_7_00) + 1);
    EXPECT_FALSE(time.known->read_if_minute_may_have_changed().has_value());    /* in doubt */
    EXPECT_EQ(time.known->read_if_minute_may_have_changed(), second_of({ 2026, 12, 26, 9, 0, 0 }));
}

TEST(clock_read_in_between_does_not_put_off_the_next_look)
{
    Time time;
    time.readings_in(1000);
    time.known->look_again_soon();
    EXPECT_EQ(time.known->read(), time.rtc.now());
    EXPECT_TRUE(time.known->read_if_minute_may_have_changed().has_value());
}

TEST(clock_goes_on_from_the_last_answer_of_an_rtc_that_cannot_be_read)
{
    Time time;
    EXPECT_EQ(time.known->read(), second_of(SATURDAY_7_00));
    time.rtc.is_readable = false;
    fake_ms() += 90 * 1000;
    EXPECT_EQ(time.known->read(), second_of({ 2026, 12, 26, 7, 1, 30 }));
    time.rtc.is_readable = true;
    time.rtc.gives_instead = LocalTime{ 2026, 15, 45, 7, 0, 0 };
    EXPECT_EQ(time.known->read(), second_of({ 2026, 12, 26, 7, 1, 30 }));
    EXPECT_EQ(time.readings_in(10 * 1000), 10);
}

TEST(clock_believes_a_time_that_does_not_fit_when_a_second_reading_agrees)
{
    Time time;
    time.readings_in(1000);
    time.rtc.gives_once = LocalTime{ 2026, 12, 26, 11, 0, 0 };
    time.known->look_again_soon();
    EXPECT_FALSE(time.known->read_if_minute_may_have_changed().has_value());
    EXPECT_EQ(time.known->read_if_minute_may_have_changed(), time.rtc.now());
    EXPECT_EQ(time.readings_in(1000), 0);

    time.rtc.set({ 2026, 12, 26, 11, 0, 0 });
    time.known->look_again_soon();
    EXPECT_FALSE(time.known->read_if_minute_may_have_changed().has_value());
    fake_ms() += 250;
    EXPECT_EQ(time.known->read_if_minute_may_have_changed(), second_of({ 2026, 12, 26, 11, 0, 0 }));
    EXPECT_EQ(time.known->read(), time.rtc.now());
}

TEST(clock_goes_on_from_the_last_answer_of_an_rtc_that_gives_another_time_at_every_reading)
{
    Time time;
    time.readings_in(1000);
    const LocalSecond start = time.rtc.now();
    time.known->look_again_soon();
    std::optional<LocalSecond> known;
    int looks = 0;
    for (; !known && looks < 10; looks++) {
        time.rtc.gives_once = LocalTime{ 2030 + looks, 5, 5, 5, 5, 5 };
        fake_ms() += 250;
        known = time.known->read_if_minute_may_have_changed();
    }
    EXPECT_EQ(looks, 4);
    EXPECT_TRUE(known >= start && known <= start + 1);  /* whole seconds: up to one behind */
    EXPECT_EQ(time.readings_in(1000), 1);
}

TEST(clock_does_not_know_the_time_before_the_first_answer)
{
    Time time;
    time.rtc.is_readable = false;
    EXPECT_FALSE(time.known->read().has_value());
    EXPECT_FALSE(time.known->read_if_minute_may_have_changed().has_value());
    time.rtc.is_readable = true;
    EXPECT_EQ(time.readings_in(1250), 2);
    EXPECT_EQ(time.known->read(), time.rtc.now());
}

TEST(long_clock_goes_on_when_the_short_one_starts_again)
{
    fake_ms() = UINT32_MAX - 999;
    LongClock clock(read_fake_ms);
    EXPECT_EQ(clock.now_ms(), 0u);
    fake_ms() += 3000;
    EXPECT_EQ(fake_ms(), 2000u);
    EXPECT_EQ(clock.now_ms(), 3000u);
    fake_ms() -= 500;                   /* back: stands still for that moment */
    EXPECT_EQ(clock.now_ms(), 3000u);
    fake_ms() += 700;
    EXPECT_EQ(clock.now_ms(), 3700u);
    for (int days = 0; days < 100; days++) {
        fake_ms() += 24 * AN_HOUR;
        clock.now_ms();
    }
    EXPECT_EQ(clock.now_ms(), 3700u + uint64_t(100) * 24 * AN_HOUR);
}
#endif /* LIFECYCLE_HOST_TEST */
