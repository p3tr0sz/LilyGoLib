#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scanner/domain/scan_plan.h"

#include "tools/host_test.h"

using namespace ble_scanner;

TEST(ble_plan_has_no_scan_at_first_and_after_cancelling)
{
    ScanPlan plan;
    EXPECT_FALSE(plan.has_next());
    EXPECT_FALSE(plan.is_due(0));
    EXPECT_EQ(plan.seconds_left(0), 0u);
    plan.scan_in(1000, 30000);
    plan.cancel();
    plan.cancel();
    EXPECT_FALSE(plan.has_next());
    EXPECT_FALSE(plan.is_due(31000));
}

TEST(ble_plan_counts_down_in_whole_seconds)
{
    ScanPlan plan;
    plan.scan_in(1000, 30000);
    EXPECT_EQ(plan.seconds_left(1000), 30u);
    EXPECT_EQ(plan.seconds_left(1999), 30u);
    EXPECT_EQ(plan.seconds_left(2000), 29u);
    EXPECT_EQ(plan.seconds_left(30999), 1u);
    EXPECT_FALSE(plan.is_due(30999));
    EXPECT_TRUE(plan.is_due(31000));
    EXPECT_EQ(plan.seconds_left(31000), 0u);
    EXPECT_EQ(plan.seconds_left(99000), 0u);
}

/* The old app took a time of 0 for "no scan". */
TEST(ble_plan_knows_a_scan_that_is_due_when_the_clock_starts_again)
{
    ScanPlan plan;
    plan.scan_in(UINT32_MAX - 999, 1000);
    EXPECT_TRUE(plan.has_next());
    EXPECT_FALSE(plan.is_due(UINT32_MAX));
    EXPECT_EQ(plan.seconds_left(UINT32_MAX - 999), 1u);
    EXPECT_TRUE(plan.is_due(0));
    EXPECT_TRUE(plan.is_due(5));
}

TEST(ble_plan_without_delay_is_due_at_once)
{
    ScanPlan plan;
    plan.scan_in(7, 0);
    EXPECT_TRUE(plan.is_due(7));
}

TEST(ble_plan_knows_every_interval)
{
    EXPECT_EQ(interval_ms(ScanEvery::Seconds15), 15000u);
    EXPECT_EQ(interval_ms(ScanEvery::Seconds30), 30000u);
    EXPECT_EQ(interval_ms(ScanEvery::Seconds60), 60000u);
    EXPECT_EQ(interval_ms(static_cast<ScanEvery>(9)), 30000u);
}
#endif
