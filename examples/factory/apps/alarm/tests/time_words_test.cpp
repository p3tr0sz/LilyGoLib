#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  time_words_test.cpp
 * @brief The time of an alarm and how long it is until it rings, at the ends of a minute, an hour and a week.
 */
#include "apps/alarm/domain/time_words.h"
#include "tools/host_test.h"

#include <string>

using namespace alarms;

static std::string rings_in(uint32_t seconds)
{
    RingsInText text;
    write_rings_in(seconds, text);
    return text;
}

static std::string rings_again_in(uint32_t seconds)
{
    RingsInText text;
    write_rings_again_in(seconds, text);
    return text;
}

TEST(time_of_an_alarm_has_two_digits_each)
{
    TimeText text;
    write_time(0, 0, text);
    EXPECT_EQ(std::string(text), "00:00");
    write_time(23, 59, text);
    EXPECT_EQ(std::string(text), "23:59");
    write_time(7, 5, text);
    EXPECT_EQ(std::string(text), "07:05");
    write_time(255, 255, text);
    EXPECT_EQ(std::string(text), "255:255");
}

TEST(rings_in_is_rounded_up_to_minutes_and_never_nothing)
{
    EXPECT_EQ(rings_in(0), "Rings in 1 min");
    EXPECT_EQ(rings_in(1), "Rings in 1 min");
    EXPECT_EQ(rings_in(59), "Rings in 1 min");
    EXPECT_EQ(rings_in(60), "Rings in 1 min");
    EXPECT_EQ(rings_in(61), "Rings in 2 min");
    EXPECT_EQ(rings_in(59 * 60), "Rings in 59 min");
}

TEST(rings_in_has_hours_from_the_sixtieth_minute_on)
{
    EXPECT_EQ(rings_in(59 * 60 + 1), "Rings in 1 h 0 min");
    EXPECT_EQ(rings_in(3600), "Rings in 1 h 0 min");
    EXPECT_EQ(rings_in(8 * 3600 + 12 * 60), "Rings in 8 h 12 min");
    EXPECT_EQ(rings_in(47 * 3600 + 59 * 60), "Rings in 47 h 59 min");
}

/* A second more than 47:59 is a minute more, and with it 48 hours. */
TEST(rings_in_has_days_and_whole_hours_from_the_forty_eighth_hour_on)
{
    constexpr uint32_t A_MINUTE = 60, AN_HOUR = 3600, A_DAY = 24 * AN_HOUR;
    EXPECT_EQ(rings_in(2 * A_DAY - A_MINUTE + 1), "Rings in 2 days");
    EXPECT_EQ(rings_in(2 * A_DAY - A_MINUTE / 2), "Rings in 2 days");
    EXPECT_EQ(rings_in(2 * A_DAY), "Rings in 2 days");
    EXPECT_EQ(rings_in(2 * A_DAY + 59 * A_MINUTE), "Rings in 2 days");
    EXPECT_EQ(rings_in(2 * A_DAY + 59 * A_MINUTE + 1), "Rings in 2 days 1 h");
    EXPECT_EQ(rings_in(6 * A_DAY + 21 * AN_HOUR + 21 * A_MINUTE), "Rings in 6 days 21 h");
    EXPECT_EQ(rings_in(7 * A_DAY - A_MINUTE), "Rings in 6 days 23 h");
    EXPECT_EQ(rings_in(7 * A_DAY), "Rings in 7 days");
    EXPECT_EQ(rings_in(UINT32_MAX), "Rings in 49710 days 6 h");
}

TEST(rings_again_in_counts_the_same_way)
{
    EXPECT_EQ(rings_again_in(9 * 60), "Rings again in 9 min");
    EXPECT_EQ(rings_again_in(8 * 60 + 1), "Rings again in 9 min");
    EXPECT_EQ(rings_again_in(8 * 60), "Rings again in 8 min");
    EXPECT_EQ(rings_again_in(0), "Rings again in 1 min");
    EXPECT_EQ(rings_again_in(UINT32_MAX), "Rings again in 49710 days 6 h");
}
#endif /* LIFECYCLE_HOST_TEST */
