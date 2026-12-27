#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  wifi_scan_and_wait_test.cpp
 * @brief Host tests for a Wi-Fi scan that a task waits for: when it is over, and how it ended.
 */
#include "tools/host_test.h"

#include "fake_wifi_scan.h"
#include "services/wifi/wifi_scan_and_wait.h"

namespace {

using std::chrono::milliseconds;

struct Bench {
    FakeWifiScan radio;
    std::vector<WifiNetwork> found = { network_of("from before", -10) };
    WifiScanHasToEnd has_to_end = [] { return false; };

    WifiScanEnd scan() { return wifi_scan_and_wait(radio, radio, found, has_to_end); }
    void end_it_after(milliseconds time)
    {
        has_to_end = [this, time] { return radio.time >= time; };
    }
};

}   // namespace

TEST(wifi_scan_gives_the_networks_and_frees_the_result)
{
    Bench bench;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
    EXPECT_STREQ(bench.found[0].ssid, "one");
    EXPECT_EQ(bench.radio.log, "start take forget ");
}

/* On its network the watch takes about 6.6 s, and Arduino gives up after 6. */
TEST(wifi_scan_that_takes_longer_than_arduino_waits_is_complete)
{
    Bench bench;
    bench.radio.takes = milliseconds(6600);
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
}

TEST(wifi_scan_is_complete_although_somebody_else_made_arduino_give_it_up)
{
    Bench bench;
    bench.radio.takes = milliseconds(8000);
    bench.radio.on_sleep = [&] { bench.radio.somebody_asks_for_the_result(); };
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
}

TEST(wifi_scan_whose_result_never_comes_has_failed_soon)
{
    Bench bench;
    bench.radio.ends = false;
    bench.radio.on_sleep = [&] { bench.radio.somebody_asks_for_the_result(); };
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    EXPECT_TRUE(bench.radio.time < milliseconds(10000));
    EXPECT_TRUE(bench.found.empty());
    EXPECT_FALSE(bench.radio.is_scanning());                /* the next scan must not meet a busy driver */
}

TEST(wifi_scan_that_never_ends_has_failed_after_15_s_and_the_driver_is_stopped)
{
    Bench bench;
    bench.radio.ends = false;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    EXPECT_TRUE(bench.radio.time == milliseconds(15000));
    EXPECT_TRUE(bench.found.empty());
    EXPECT_FALSE(bench.radio.is_scanning());
    EXPECT_EQ(bench.radio.log, "start stop forget ");
}

TEST(wifi_scan_that_does_not_even_stop_does_not_hold_up_its_task_or_the_next_scan)
{
    Bench bench;
    bench.radio.ends = bench.radio.answers_to_stop = false;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    EXPECT_TRUE(bench.radio.time <= milliseconds(15300));
    EXPECT_TRUE(bench.radio.look() != RadioScan::Running);
}

TEST(wifi_scan_the_driver_refuses_has_failed)
{
    Bench bench;
    bench.radio.is_refused = true;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    EXPECT_TRUE(bench.found.empty());
    EXPECT_EQ(bench.radio.log, "start ");
}

TEST(wifi_scan_the_driver_cuts_off_has_failed_and_is_not_one_without_networks)
{
    Bench bench;
    bench.radio.how = RadioScan::Interrupted;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    EXPECT_TRUE(bench.found.empty());
    EXPECT_EQ(bench.radio.log, "start stop forget ");
}

TEST(wifi_scan_that_finds_nothing_is_complete)
{
    Bench bench;
    bench.radio.networks.clear();
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_TRUE(bench.found.empty());
}

TEST(wifi_scan_that_has_to_end_before_its_start_does_not_touch_the_radio)
{
    Bench bench;
    bench.end_it_after(milliseconds(0));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.found.empty());
    EXPECT_EQ(bench.radio.log, "");
}

TEST(wifi_scan_that_has_to_end_in_the_middle_stops_the_driver_at_once)
{
    Bench bench;
    bench.end_it_after(milliseconds(1000));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.radio.time == milliseconds(1000));
    EXPECT_FALSE(bench.radio.is_scanning());
    EXPECT_EQ(bench.radio.log, "start stop forget ");
}

TEST(wifi_scan_that_has_to_end_in_the_moment_of_its_end_is_stopped)
{
    Bench bench;
    bench.end_it_after(bench.radio.takes);
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.found.empty());
}

/* Arduino has given the scan up, so no bit says that the driver goes on. */
TEST(wifi_scan_that_arduino_gave_up_is_still_stopped_when_it_has_to_end)
{
    Bench bench;
    bench.radio.takes = milliseconds(8000);
    bench.radio.on_sleep = [&] { bench.radio.somebody_asks_for_the_result(); };
    bench.end_it_after(milliseconds(6500));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_FALSE(bench.radio.is_scanning());
}

/* The end of a scan that was stopped may come after a few ms. Forgotten before it, it would pass for that of the next. */
TEST(wifi_scan_that_arduino_gave_up_waits_for_the_driver_to_end_before_it_forgets)
{
    Bench bench;
    bench.radio.takes = milliseconds(6550);
    bench.radio.answers_to_stop = false;
    bench.radio.on_sleep = [&] { bench.radio.somebody_asks_for_the_result(); };
    bench.end_it_after(milliseconds(6500));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_FALSE(bench.radio.is_scanning());
    EXPECT_TRUE(bench.radio.time < milliseconds(6700));
}

TEST(wifi_scan_joins_one_that_runs_and_leaves_its_result_to_whoever_started_it)
{
    Bench bench;
    bench.radio.begin_for_somebody_else();
    bench.radio.sleep(milliseconds(2000));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
    EXPECT_TRUE(bench.radio.time == milliseconds(3000));
    EXPECT_EQ(bench.radio.log, "take ");
}

TEST(wifi_scan_that_has_to_end_also_stops_the_one_it_has_joined)
{
    Bench bench;
    bench.radio.begin_for_somebody_else();
    bench.end_it_after(milliseconds(500));
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Stopped);
    EXPECT_FALSE(bench.radio.is_scanning());
}

TEST(wifi_scan_works_again_after_one_that_failed)
{
    Bench bench;
    bench.radio.ends = false;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Failed);
    bench.radio.ends = true;
    EXPECT_TRUE(bench.scan() == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
}

#endif /* LIFECYCLE_HOST_TEST */
