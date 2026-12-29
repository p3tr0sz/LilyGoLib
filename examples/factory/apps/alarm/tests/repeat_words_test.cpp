#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  repeat_words_test.cpp
 * @brief The days of an alarm in words: the usual sets, up to three days, more of them, and any set at all.
 */
#include "apps/alarm/domain/repeat_words.h"
#include "tools/host_test.h"

#include <set>
#include <string>

using namespace alarms;

static std::string words_of(uint8_t days)
{
    RepeatText text;
    write_repeat(days, text);
    return text;
}

TEST(repeat_of_a_usual_set_has_its_name)
{
    EXPECT_EQ(words_of(0), "Once");
    EXPECT_EQ(words_of(0x7F), "Every day");
    EXPECT_EQ(words_of(0b0111110), "Weekdays");
    EXPECT_EQ(words_of(0b1000001), "Weekends");
}

TEST(repeat_on_one_day_has_that_day_and_bit_0_is_sunday)
{
    static const char *const DAYS[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    for (int day = 0; day < 7; day++) EXPECT_EQ(words_of(static_cast<uint8_t>(1 << day)), DAYS[day]);
}

TEST(repeat_of_up_to_three_days_has_three_letters_and_begins_on_monday)
{
    EXPECT_EQ(words_of(0b0101010), "Mon Wed Fri");
    EXPECT_EQ(words_of(0b0001001), "Wed Sun");
}

TEST(repeat_of_four_to_six_days_has_two_letters)
{
    EXPECT_EQ(words_of(0b0011111), "Mo Tu We Th Su");
    EXPECT_EQ(words_of(0b0101011), "Mo We Fr Su");
    EXPECT_EQ(words_of(0b1111110), "Mo Tu We Th Fr Sa");
}

TEST(repeat_of_every_set_of_days_has_words_of_its_own)
{
    std::set<std::string> words;
    for (int days = 0; days < 128; days++) words.insert(words_of(static_cast<uint8_t>(days)));
    EXPECT_EQ(words.size(), 128u);
}
#endif /* LIFECYCLE_HOST_TEST */
