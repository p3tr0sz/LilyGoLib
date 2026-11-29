#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_ram_watch.cpp
 * @brief Host tests for ram_watch: the internal-RAM lines logged at app open and close.
 */
#include "host_test.h"
#include "lifecycle_test_platform.h"

#include "../lifecycle/ram_watch.h"

static void fresh(void)
{
    ram_watch_app_closed();          /* forget an app a previous test left open */
    test_platform_clear_log();
}

TEST(open_logs_free_and_largest_block)
{
    fresh();
    test_platform_set_ram(40960, 20480);
    ram_watch_app_opened("BLE Scan");
    EXPECT_STREQ(test_platform_log(), "open 'BLE Scan': free_internal=40960 largest_internal=20480\n");
}

TEST(close_logs_the_change_since_open)
{
    fresh();
    test_platform_set_ram(40960, 20480);
    ram_watch_app_opened("BLE Scan");
    test_platform_clear_log();
    test_platform_set_ram(39960, 18000);
    ram_watch_app_closed();
    EXPECT_STREQ(test_platform_log(),
                 "close 'BLE Scan': free_internal=39960 (-1000 since open) largest_internal=18000\n");
}

TEST(close_reports_a_gain_with_a_plus)
{
    fresh();
    test_platform_set_ram(30000, 10000);
    ram_watch_app_opened("Player");
    test_platform_clear_log();
    test_platform_set_ram(46384, 20000);
    ram_watch_app_closed();
    EXPECT_STREQ(test_platform_log(),
                 "close 'Player': free_internal=46384 (+16384 since open) largest_internal=20000\n");
}

TEST(close_without_open_logs_nothing)
{
    fresh();
    ram_watch_app_closed();
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(second_close_logs_nothing)
{
    fresh();
    ram_watch_app_opened("Timer");
    ram_watch_app_closed();
    test_platform_clear_log();
    ram_watch_app_closed();
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(refusal_logs_the_reason_and_ends_the_open)
{
    fresh();
    ram_watch_app_opened("BLE Scan");
    test_platform_clear_log();
    ram_watch_app_refused("Not enough memory for Bluetooth (31 KB free).");
    EXPECT_STREQ(test_platform_log(), "refused 'BLE Scan': Not enough memory for Bluetooth (31 KB free).\n");
    test_platform_clear_log();
    ram_watch_app_closed();                      /* nothing was open any more */
    ram_watch_app_refused("again");
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(long_app_name_is_cut_not_overflowed)
{
    fresh();
    test_platform_set_ram(1, 1);
    ram_watch_app_opened("An app name far longer than any watch screen could ever show");
    EXPECT_STREQ(test_platform_log(),
                 "open 'An app name far longer than any': free_internal=1 largest_internal=1\n");
}

#endif /* LIFECYCLE_HOST_TEST */
