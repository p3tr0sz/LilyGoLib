#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  kept_wifi_scan_test.cpp
 * @brief Host tests for what a page of the web desktop keeps of its Wi-Fi scans.
 */
#include "tools/host_test.h"

#include "fake_wifi_scan.h"
#include "services/wifi/kept_wifi_scan.h"

static constexpr uint32_t AGE_MS = 20000;

TEST(kept_wifi_scan_has_no_outcome_before_the_first_end)
{
    KeptWifiScan kept;
    EXPECT_FALSE(kept.result().is_scanning);
    EXPECT_TRUE(wifi_scan_outcome(kept.result().outcome) == nullptr);
    EXPECT_TRUE(kept.begin());
    EXPECT_TRUE(kept.result().is_scanning);
    EXPECT_TRUE(wifi_scan_outcome(kept.result().outcome) == nullptr);
    EXPECT_EQ(kept.result().ended_at, 0);
}

TEST(kept_wifi_scan_puts_the_strongest_network_first)
{
    KeptWifiScan kept;
    kept.begin();
    kept.end(WifiScanEnd::Complete, { network_of("weak", -80), network_of("strong", -40) }, 100, 0);
    const KeptWifiNetworks result = kept.result();
    EXPECT_FALSE(result.is_scanning);
    EXPECT_STREQ(wifi_scan_outcome(result.outcome), "complete");
    EXPECT_EQ(result.ended_at, 100);
    EXPECT_EQ(result.networks.size(), 2u);
    EXPECT_STREQ(result.networks[0].ssid, "strong");
}

TEST(kept_wifi_scan_keeps_the_last_complete_list_when_one_fails_or_is_stopped)
{
    KeptWifiScan kept;
    kept.begin();
    kept.end(WifiScanEnd::Complete, { network_of("a", -40) }, 100, 0);
    kept.begin();
    kept.end(WifiScanEnd::Failed, {}, 200, 0);
    EXPECT_STREQ(wifi_scan_outcome(kept.result().outcome), "failed");
    kept.begin();
    kept.end(WifiScanEnd::Stopped, { network_of("half", -50) }, 300, 0);
    const KeptWifiNetworks result = kept.result();
    EXPECT_STREQ(wifi_scan_outcome(result.outcome), "stopped");
    EXPECT_FALSE(result.is_scanning);
    EXPECT_EQ(result.ended_at, 100);
    EXPECT_EQ(result.networks.size(), 1u);
    EXPECT_STREQ(result.networks[0].ssid, "a");
}

TEST(kept_wifi_scan_takes_a_complete_scan_without_networks_for_a_result)
{
    KeptWifiScan kept;
    kept.begin();
    kept.end(WifiScanEnd::Complete, { network_of("a", -40) }, 100, 0);
    kept.begin();
    kept.end(WifiScanEnd::Complete, {}, 200, 0);
    EXPECT_STREQ(wifi_scan_outcome(kept.result().outcome), "complete");
    EXPECT_TRUE(kept.result().networks.empty());
    EXPECT_EQ(kept.result().ended_at, 200);
}

TEST(kept_wifi_scan_runs_once_however_often_it_is_asked_for)
{
    KeptWifiScan kept;
    EXPECT_TRUE(kept.begin());
    EXPECT_FALSE(kept.begin());
    EXPECT_FALSE(kept.begin_if_older(AGE_MS * 5, AGE_MS));
    kept.end(WifiScanEnd::Failed, {}, 100, 0);
    EXPECT_TRUE(kept.begin());
}

/* Else a page that asks until the scan is over would start the next one with its last question. */
TEST(kept_wifi_scan_is_not_repeated_too_soon_however_the_last_one_ended)
{
    for (WifiScanEnd how : { WifiScanEnd::Complete, WifiScanEnd::Failed, WifiScanEnd::Stopped }) {
        KeptWifiScan kept;
        EXPECT_TRUE(kept.begin_if_older(5, AGE_MS));                    /* there was none yet */
        kept.end(how, {}, 100, UINT32_MAX - 10);
        EXPECT_FALSE(kept.begin_if_older(100, AGE_MS));                 /* the counter has started again at 0 */
        EXPECT_FALSE(kept.begin_if_older(AGE_MS - 12, AGE_MS));
        EXPECT_TRUE(kept.begin_if_older(AGE_MS - 11, AGE_MS));
    }
}

#endif /* LIFECYCLE_HOST_TEST */
