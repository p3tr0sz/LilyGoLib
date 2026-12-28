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
    EXPECT_EQ(rings_in(7 * 24 * 3600), "Rings in 168 h 0 min");
    EXPECT_EQ(rings_in(UINT32_MAX), "Rings in 1193046 h 29 min");
}

TEST(rings_again_in_counts_the_same_way)
{
    EXPECT_EQ(rings_again_in(9 * 60), "Rings again in 9 min");
    EXPECT_EQ(rings_again_in(8 * 60 + 1), "Rings again in 9 min");
    EXPECT_EQ(rings_again_in(8 * 60), "Rings again in 8 min");
    EXPECT_EQ(rings_again_in(0), "Rings again in 1 min");
    EXPECT_EQ(rings_again_in(UINT32_MAX), "Rings again in 1193046 h 29 min");
}
#endif /* LIFECYCLE_HOST_TEST */
