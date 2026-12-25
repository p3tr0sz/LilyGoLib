#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  worst_first_test.cpp
 * @brief Host tests for lost_more(), by which GET /api/memory orders apps; the order for people is in
 *        memory_page_cases.tsv.
 */
#include "tools/host_test.h"

#include "apps/monitor/application/worst_first.h"

static AppRamRow row(int32_t worst_free, int32_t worst_largest)
{
    AppRamRow out = {};
    out.worst_free = worst_free;
    out.worst_largest = worst_largest;
    return out;
}

TEST(lost_more_goes_by_free_then_by_the_largest_block)
{
    EXPECT_TRUE(lost_more(row(-2, 0), row(-1, -9)));
    EXPECT_FALSE(lost_more(row(-1, -9), row(-2, 0)));
    EXPECT_TRUE(lost_more(row(-1, -9), row(-1, 0)));
    EXPECT_FALSE(lost_more(row(-1, 0), row(-1, 0)));
    EXPECT_TRUE(lost_more(row(0, 0), row(1, 0)));
}

#endif /* LIFECYCLE_HOST_TEST */
