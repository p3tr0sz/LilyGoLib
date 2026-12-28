#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  steps_file_test.cpp
 * @brief Host tests for steps.json: what is written comes back, and nothing of older firmware or of a damaged file does.
 */
#include "tools/host_test.h"

#include "services/steps/steps_file.h"

static bool is_nothing(const std::string &text)
{
    const KeptDays days = days_in_steps_file(text);
    return !days.today && !days.other;
}

TEST(steps_file_gives_back_both_days)
{
    const std::string text = steps_file_text({ DayOfSteps{ 20449, 5000 }, DayOfSteps{ 20448, 0 } });
    EXPECT_STREQ(text.c_str(), "{\"today\":20449,\"steps\":5000,\"other_day\":20448,\"other_steps\":0}\n");
    const KeptDays days = days_in_steps_file(text);
    EXPECT_TRUE(days.today && days.today->day == 20449 && days.today->steps == 5000);
    EXPECT_TRUE(days.other && days.other->day == 20448 && days.other->steps == 0);
}

TEST(steps_file_of_one_day_or_none)
{
    const std::string text = steps_file_text({ DayOfSteps{ 20449, 5000 }, std::nullopt });
    EXPECT_STREQ(text.c_str(), "{\"today\":20449,\"steps\":5000}\n");
    EXPECT_TRUE(days_in_steps_file(text).today->steps == 5000);
    EXPECT_FALSE(days_in_steps_file(text).other.has_value());
    EXPECT_TRUE(is_nothing(steps_file_text({})));
}

TEST(steps_file_of_older_firmware_is_never_taken)
{
    EXPECT_TRUE(is_nothing("{\"year\":126,\"day\":0,\"steps\":81234}\n"));
    EXPECT_TRUE(is_nothing("{\"year\":125,\"day\":360,\"steps\":5000}\n"));
}

TEST(steps_file_with_spaces_and_lines_is_read)
{
    EXPECT_TRUE(days_in_steps_file("{\n  \"today\": 20449,\n  \"steps\": 7\n}\n").today->steps == 7);
}

TEST(steps_file_that_is_damaged_gives_nothing)
{
    const std::string whole = steps_file_text({ DayOfSteps{ 20449, 5000 }, DayOfSteps{ 20448, 700 } });
    for (size_t length = 0; length + 2 <= whole.size(); length++) EXPECT_TRUE(is_nothing(whole.substr(0, length)));
    for (const char *text : { "", "null", "[]", "{\"today\":20449,\"steps\":-5}", "{\"today\":-1,\"steps\":5}",
                              "{\"today\":0,\"steps\":5}", "{\"today\":20449,\"steps\":99999999}",
                              "{\"today\":99999999999,\"steps\":5}", "{\"today\":\"x\",\"steps\":5}" }) {
        EXPECT_TRUE(is_nothing(text));
    }
}

TEST(steps_file_with_the_same_day_twice_counts_it_once)
{
    const KeptDays days = days_in_steps_file("{\"today\":20449,\"steps\":5,\"other_day\":20449,\"other_steps\":9}");
    EXPECT_TRUE(days.today && days.today->steps == 5);
    EXPECT_FALSE(days.other.has_value());
}

TEST(steps_file_can_read_the_largest_number_it_writes)
{
    const std::string text = steps_file_text({ DayOfSteps{ 999999, UINT32_MAX }, DayOfSteps{ 1, UINT32_MAX } });
    const KeptDays days = days_in_steps_file(text);
    EXPECT_TRUE(days.today && days.today->steps == 9999999 && days.other && days.other->steps == 9999999);
}
#endif
