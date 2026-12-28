#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  presets_test.cpp
 * @brief Which lengths are presets, down to the second beside them.
 */
#include "apps/timer/domain/presets.h"
#include "tools/host_test.h"

#include <initializer_list>

using namespace timer;

TEST(presets_are_the_six_lengths_on_the_page)
{
    for (const uint32_t minutes : { 1, 3, 5, 10, 15, 30 }) {
        EXPECT_TRUE(is_preset(minutes * 60));
        EXPECT_FALSE(is_preset(minutes * 60 - 1));
        EXPECT_FALSE(is_preset(minutes * 60 + 1));
        EXPECT_FALSE(is_preset(minutes));
    }
    for (const uint32_t other : { 0u, 2 * 60u, 60 * 60u, UINT32_MAX }) EXPECT_FALSE(is_preset(other));
}
#endif /* LIFECYCLE_HOST_TEST */
