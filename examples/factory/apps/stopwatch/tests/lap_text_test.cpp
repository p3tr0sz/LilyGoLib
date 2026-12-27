#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lap_text_test.cpp
 * @brief The time of a lap in words, where a digit or a colon more begins.
 */
#include "apps/stopwatch/domain/lap_text.h"
#include "tools/host_test.h"

#include <string>

using namespace stopwatch;

namespace {

constexpr uint64_t A_SECOND = 1000, A_MINUTE = 60 * A_SECOND, AN_HOUR = 60 * A_MINUTE;

std::string text_of(uint64_t milliseconds)
{
    LapText text;
    write_lap_time(milliseconds, text);
    return text;
}

}   // namespace

TEST(lap_time_has_minutes_seconds_and_hundredths)
{
    EXPECT_EQ(text_of(0), "00:00.00");
    EXPECT_EQ(text_of(12340), "00:12.34");
    EXPECT_EQ(text_of(A_MINUTE - 1), "00:59.99");
    EXPECT_EQ(text_of(A_MINUTE), "01:00.00");
}

TEST(lap_time_is_cut_to_hundredths_and_not_rounded)
{
    EXPECT_EQ(text_of(9), "00:00.00");
    EXPECT_EQ(text_of(10), "00:00.01");
    EXPECT_EQ(text_of(19), "00:00.01");
}

TEST(lap_time_has_hours_from_the_first_one_on)
{
    EXPECT_EQ(text_of(AN_HOUR - 1), "59:59.99");
    EXPECT_EQ(text_of(AN_HOUR), "1:00:00.00");
    EXPECT_EQ(text_of(10 * AN_HOUR - 1), "9:59:59.99");
    EXPECT_EQ(text_of(10 * AN_HOUR), "10:00:00.00");
    EXPECT_EQ(text_of(100 * AN_HOUR - 1), "99:59:59.99");
    EXPECT_EQ(text_of(100 * AN_HOUR), "100:00:00.00");
}

TEST(lap_time_goes_on_after_49_days)
{
    EXPECT_EQ(text_of(UINT32_MAX), "1193:02:47.29");
    EXPECT_EQ(text_of(uint64_t(UINT32_MAX) + 5), "1193:02:47.30");
}

TEST(lap_time_of_any_length_fits)
{
    EXPECT_TRUE(text_of(UINT64_MAX).size() < sizeof(LapText) - 1);
}
#endif /* LIFECYCLE_HOST_TEST */
