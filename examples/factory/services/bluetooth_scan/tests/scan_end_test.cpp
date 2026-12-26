#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scan_end_test.cpp
 * @brief Which ends of a scan are good ones. The numbers are NimBLE's, from host/ble_hs.h.
 */
#include "tools/host_test.h"

#include "services/bluetooth_scan/scan_end.h"

static constexpr int NO_ERROR = 0;
static constexpr int NOT_SYNCED = 22;       /* BLE_HS_ENOTSYNCED: said once more when the chip is back */
static constexpr int PREEMPTED = 29;        /* BLE_HS_EPREEMPTED: NimBLE needed the chip, or is shut down */

TEST(scan_end_with_the_time_up_is_a_finished_scan)
{
    EXPECT_TRUE(scan_end(NO_ERROR, HostState::Working) == ScanEnd::Finished);
}

TEST(scan_end_by_a_chip_reset_is_an_interrupted_scan_although_the_reason_is_0)
{
    EXPECT_TRUE(scan_end(NO_ERROR, HostState::Resetting) == ScanEnd::Interrupted);
}

TEST(scan_end_with_a_reason_is_never_a_finished_scan)
{
    for (const int reason : { NOT_SYNCED, PREEMPTED, -1 }) {
        EXPECT_TRUE(scan_end(reason, HostState::Working) == ScanEnd::Interrupted);
        EXPECT_TRUE(scan_end(reason, HostState::Resetting) == ScanEnd::Interrupted);
    }
}

TEST(scan_end_while_bluetooth_is_switched_off_says_so)
{
    for (const int reason : { NO_ERROR, NOT_SYNCED, PREEMPTED }) {
        EXPECT_TRUE(scan_end(reason, HostState::Stopping) == ScanEnd::BluetoothOff);
    }
}
#endif
