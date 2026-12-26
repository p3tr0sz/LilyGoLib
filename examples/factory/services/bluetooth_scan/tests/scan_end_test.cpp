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
    EXPECT_TRUE(scan_end(NO_ERROR, ChipSync::InSync) == ScanEnd::Finished);
}

TEST(scan_end_by_a_chip_reset_is_not_a_finished_scan_although_the_reason_is_0)
{
    EXPECT_TRUE(scan_end(NO_ERROR, ChipSync::Lost) == ScanEnd::BluetoothLost);
}

TEST(scan_end_with_a_reason_is_never_a_finished_scan)
{
    for (const int reason : { NOT_SYNCED, PREEMPTED, -1 }) {
        EXPECT_TRUE(scan_end(reason, ChipSync::InSync) == ScanEnd::BluetoothLost);
        EXPECT_TRUE(scan_end(reason, ChipSync::Lost) == ScanEnd::BluetoothLost);
    }
}
#endif
