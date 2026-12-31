#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  length_text_test.cpp
 * @brief A length on a round button, for each set of units it can have.
 */
#include "apps/timer/domain/length_text.h"
#include "tools/host_test.h"

#include <string>

using namespace timer;

static std::string text_of(uint32_t seconds)
{
    LengthText text;
    write_length(seconds, text);
    return text;
}

TEST(length_of_one_unit_has_the_number_over_it)
{
    EXPECT_EQ(text_of(1), "1\ns");
    EXPECT_EQ(text_of(45), "45\ns");
    EXPECT_EQ(text_of(60), "1\nmin");
    EXPECT_EQ(text_of(30 * 60), "30\nmin");
    EXPECT_EQ(text_of(3600), "1\nh");
    EXPECT_EQ(text_of(23 * 3600), "23\nh");
}

TEST(length_of_two_units_has_a_line_for_each)
{
    EXPECT_EQ(text_of(302), "5 min\n2 s");
    EXPECT_EQ(text_of(5400), "1 h\n30 min");
    EXPECT_EQ(text_of(3601), "1 h\n1 s");
    EXPECT_EQ(text_of(3599), "59 min\n59 s");
}

TEST(length_of_all_three_units_reads_as_a_clock)
{
    EXPECT_EQ(text_of(3910), "1:05:10");
    EXPECT_EQ(text_of(3661), "1:01:01");
    EXPECT_EQ(text_of(24 * 3600 - 1), "23:59:59");
}

TEST(length_on_one_line_has_spaces_for_the_breaks)
{
    LengthText text;
    write_length_on_one_line(300, text);
    EXPECT_STREQ(text, "5 min");
    write_length_on_one_line(5400, text);
    EXPECT_STREQ(text, "1 h 30 min");
    write_length_on_one_line(3910, text);
    EXPECT_STREQ(text, "1:05:10");
}

TEST(length_of_nothing_is_empty_and_any_number_fits)
{
    EXPECT_EQ(text_of(0), "");
    EXPECT_EQ(text_of(UINT32_MAX), "1193046:28:15");
}
#endif /* LIFECYCLE_HOST_TEST */
