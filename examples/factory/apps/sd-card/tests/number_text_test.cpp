#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  number_text_test.cpp
 * @brief Host tests for the numbers of a card as a person reads them.
 */
#include "tools/host_test.h"

#include "apps/sd-card/domain/number_text.h"

#include <cstring>

using namespace sd_card;

static bool is(const NumberText &text, const char *wanted)
{
    if (!strcmp(text.data(), wanted)) return true;
    printf("       it is \"%s\", not \"%s\"\n", text.data(), wanted);
    return false;
}

TEST(sd_card_speed_is_told_in_the_unit_that_fits)
{
    EXPECT_TRUE(is(speed_text(4000000), "4 MHz"));
    EXPECT_TRUE(is(speed_text(20000000), "20 MHz"));
    EXPECT_TRUE(is(speed_text(2500000), "2.5 MHz"));
    EXPECT_TRUE(is(speed_text(26666666), "26.7 MHz"));
    EXPECT_TRUE(is(speed_text(1000000), "1 MHz"));
    EXPECT_TRUE(is(speed_text(800000), "800 kHz"));
    EXPECT_TRUE(is(speed_text(400000), "400 kHz"));
}

TEST(sd_card_size_is_told_in_the_unit_that_fits)
{
    constexpr uint64_t MB = 1024 * 1024;
    EXPECT_TRUE(is(size_text(30436 * MB), "29.7 GB"));
    EXPECT_TRUE(is(size_text(1024 * MB), "1.0 GB"));
    EXPECT_TRUE(is(size_text(1024 * MB - 1), "1023 MB"));
    EXPECT_TRUE(is(size_text(MB - 1), "0 MB"));
    EXPECT_TRUE(is(size_text(uint64_t{ 2 } * 1024 * 1024 * MB), "2048.0 GB"));     /* the largest there is */
}

TEST(sd_card_rate_is_told_in_kilobytes)
{
    EXPECT_TRUE(is(rate_text(1020000), "996.1 KB/s"));
    EXPECT_TRUE(is(rate_text(1024), "1.0 KB/s"));
    EXPECT_TRUE(is(rate_text(40), "0.0 KB/s"));
    EXPECT_TRUE(is(rate_text(UINT32_MAX), "4194304.0 KB/s"));
}
#endif
