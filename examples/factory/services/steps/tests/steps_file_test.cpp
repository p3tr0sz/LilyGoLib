#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  steps_file_test.cpp
 * @brief Host tests for steps.json: what is written comes back, the file of the firmware before loses nothing, and nothing is
 *        taken of an older or damaged one.
 */
#include "tools/host_test.h"

#include "kept.h"
#include "services/steps/steps_file.h"

static bool is_nothing(const std::string &text)
{
    return days_in_steps_file(text) == KeptDays{};
}

static KeptDays full_days(int32_t today, uint32_t steps)
{
    KeptDays days;
    for (size_t i = 0; i < KeptDays::MOST; i++) days.append({ today - static_cast<int32_t>(i), steps });
    return days;
}

TEST(steps_file_gives_back_all_days_in_their_order)
{
    const KeptDays days = kept({ { 20449, 5000 }, { 30000, 40 }, { 20448, 0 }, { 20446, 700 } });
    const std::string text = steps_file_text(days);
    EXPECT_STREQ(text.c_str(), "{\"today\":20449,\"steps\":5000,\"before\":[[30000,40],[20448,0],[20446,700]]}\n");
    EXPECT_TRUE(days_in_steps_file(text) == days);
}

TEST(steps_file_of_every_number_of_days)
{
    KeptDays days;
    EXPECT_EQ(steps_file_text(days), "{}\n");
    EXPECT_TRUE(is_nothing(steps_file_text(days)));
    for (int32_t day = 20449; days.append({ day, 5000 }); day--) EXPECT_TRUE(days_in_steps_file(steps_file_text(days)) == days);
    EXPECT_EQ(steps_file_text(kept({ { 20449, 5000 } })), "{\"today\":20449,\"steps\":5000}\n");
    EXPECT_EQ(steps_file_text(kept({ { 20449, 5000 }, { 20448, 7 } })),
              "{\"today\":20449,\"steps\":5000,\"before\":[[20448,7]]}\n");
}

TEST(steps_file_of_the_firmware_before_loses_nothing)
{
    EXPECT_TRUE(days_in_steps_file("{\"today\":20449,\"steps\":5000,\"other_day\":20448,\"other_steps\":0}\n")
                == kept({ { 20449, 5000 }, { 20448, 0 } }));
    EXPECT_TRUE(days_in_steps_file("{\"today\":20449,\"steps\":5000}\n") == kept({ { 20449, 5000 } }));
}

TEST(steps_file_of_firmware_before_december_is_never_taken)
{
    EXPECT_TRUE(is_nothing("{\"year\":126,\"day\":0,\"steps\":81234}\n"));
    EXPECT_TRUE(is_nothing("{\"year\":125,\"day\":360,\"steps\":5000}\n"));
}

TEST(steps_file_with_spaces_and_lines_is_read)
{
    EXPECT_TRUE(days_in_steps_file("{\n  \"today\": 20449,\n  \"steps\": 7,\n  \"before\": [\n    [ 20448, 9 ],\n    [ 20447, 8 ]\n  ]\n}\n")
                == kept({ { 20449, 7 }, { 20448, 9 }, { 20447, 8 } }));
}

TEST(steps_file_that_is_cut_off_gives_nothing)
{
    for (const std::string &whole : { steps_file_text(full_days(20449, 5000)),
                                      std::string("{\"today\":20449,\"steps\":5000,\"other_day\":20448,\"other_steps\":700}\n") }) {
        for (size_t length = 0; length + 2 <= whole.size(); length++) EXPECT_TRUE(is_nothing(whole.substr(0, length)));
        EXPECT_FALSE(is_nothing(whole));
    }
}

TEST(steps_file_that_is_damaged_gives_nothing)
{
    for (const char *text : { "", "null", "[]", "{\"today\":20449,\"steps\":-5}", "{\"today\":-1,\"steps\":5}",
                              "{\"today\":0,\"steps\":5}", "{\"today\":20449,\"steps\":99999999}",
                              "{\"today\":99999999999,\"steps\":5}", "{\"today\":\"x\",\"steps\":5}",
                              "{\"today\":20449,\"steps\":5,\"before\":[]}", "{\"today\":20449,\"steps\":5,\"before\":[[20448]]}",
                              "{\"today\":20449,\"steps\":5,\"before\":[[20448,7],]}", "{\"today\":20449,\"steps\":5,\"else\":1}",
                              "{\"today\":20449,\"steps\":5,\"before\":[[20448,99999999]]}",
                              "{\"today\":20449,\"steps\":5,\"before\":[[20448,7]}" }) {
        EXPECT_TRUE(is_nothing(text));
    }
}

TEST(steps_file_skips_a_day_that_cannot_be_and_keeps_the_others)
{
    const KeptDays today_only = kept({ { 20449, 5 } });
    EXPECT_TRUE(days_in_steps_file("{\"today\":20449,\"steps\":5,\"other_day\":20449,\"other_steps\":9}") == today_only);
    EXPECT_TRUE(days_in_steps_file("{\"today\":20449,\"steps\":5,\"other_day\":-3,\"other_steps\":9}") == today_only);
    EXPECT_TRUE(days_in_steps_file("{\"today\":20449,\"steps\":5,\"before\":[[0,9],[20449,9],[20447,-1],[20448,7]]}")
                == kept({ { 20449, 5 }, { 20448, 7 } }));
}

TEST(steps_file_with_more_days_than_fit_keeps_the_first)
{
    std::string text = "{\"today\":20449,\"steps\":5,\"before\":[[20448,5]";
    for (int day = 20447; day > 20430; day--) text += ",[" + std::to_string(day) + ",5]";
    EXPECT_TRUE(days_in_steps_file(text + "]}") == full_days(20449, 5));
}

TEST(steps_file_can_read_the_largest_numbers_it_writes)
{
    EXPECT_TRUE(days_in_steps_file(steps_file_text(full_days(999999, UINT32_MAX))) == full_days(999999, 9999999));
}
#endif
