#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  paused_scan_test.cpp
 * @brief Host tests for Bluetooth scans in the background while an app pauses them. The test is the UI thread inside
 *        its loop, so it holds the board lock. Also run under the thread sanitizer.
 */
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include "fake_radio.h"
#include "services/background_scans/background_scans.h"
#include "services/bluetooth_scan/scan_and_wait.h"
#include "services/board/board_lock.h"

#include <atomic>
#include <thread>

namespace {

struct InsideTheLoop {
    InsideTheLoop() { board_lock_take(); }
    ~InsideTheLoop() { board_lock_give(); background_scans_resume(); }
};

/* As Sentinel and the desktop do it. Failed: paused, or broken off. */
WaitedScan scan_in_the_background(SharedScanner &scanner, uint32_t duration_ms = 20000)
{
    const BackgroundScan scan;
    if (!scan) return WaitedScan::Failed;
    BluetoothScanSettings settings;
    settings.duration_ms = duration_ms;
    std::vector<StoredReport> found;
    return scan_and_wait(scanner, settings, found, ScanWaits(), [&] { return scan.is_broken_off(); });
}

bool is_free(SharedScanner &scanner)
{
    return scanner.wait_until_free(std::chrono::milliseconds(0));
}

}   // namespace

TEST(paused_scans_end_the_one_that_hears_and_the_one_that_waits_for_its_turn)
{
    const InsideTheLoop ui_thread;
    FakeRadio radio;
    SharedScanner scanner(radio);
    Gate hears, waits;
    radio.during_start = [&] { hears.open(); };
    WaitedScan desktop_end = WaitedScan::Complete, sentinel_end = WaitedScan::Complete;
    std::thread desktop([&] { desktop_end = scan_in_the_background(scanner); });
    hears.wait();
    std::thread sentinel([&] {
        const BackgroundScan scan;
        std::vector<StoredReport> found;
        sentinel_end = scan_and_wait(scanner, BluetoothScanSettings(), found, ScanWaits(), [&] {
            waits.open();
            return scan.is_broken_off();
        });
    });
    waits.wait();
    EXPECT_TRUE(background_scans_pause());
    EXPECT_TRUE(is_free(scanner));
    desktop.join();
    sentinel.join();
    EXPECT_TRUE(desktop_end == WaitedScan::Failed);
    EXPECT_TRUE(sentinel_end == WaitedScan::Failed);
    EXPECT_EQ(radio.log, "start cancel ");
}

/* It has looked, then the pause begins, then it starts. The pause waits for it all the same. */
TEST(paused_scans_end_the_one_that_slips_in_before_its_start)
{
    const InsideTheLoop ui_thread;
    FakeRadio radio;
    SharedScanner scanner(radio);
    Gate has_looked;
    WaitedScan end = WaitedScan::Complete;
    std::thread desktop([&] {
        const BackgroundScan scan;
        std::vector<StoredReport> found;
        int looks = 0;
        end = scan_and_wait(scanner, BluetoothScanSettings(), found, ScanWaits(), [&] {
            if (looks++ > 0) return scan.is_broken_off();
            has_looked.open();
            while (!background_scans_are_paused()) std::this_thread::yield();
            return false;
        });
    });
    has_looked.wait();
    EXPECT_TRUE(background_scans_pause());
    EXPECT_TRUE(is_free(scanner));
    desktop.join();
    EXPECT_TRUE(end == WaitedScan::Failed);
    EXPECT_EQ(radio.log, "start cancel ");
}

/* A stuck chip takes seconds to end a scan. Only the task that scans waits for it. */
TEST(paused_scans_are_refused_when_the_radio_does_not_let_go_and_its_late_end_counts)
{
    const InsideTheLoop ui_thread;
    FakeRadio radio;
    SharedScanner scanner(radio);
    Gate hears, lets_go;
    radio.during_start = [&] { hears.open(); };
    radio.during_cancel = [&] { lets_go.wait(); };
    std::thread desktop([&] { scan_in_the_background(scanner); });
    hears.wait();
    const auto began = std::chrono::steady_clock::now();
    EXPECT_FALSE(background_scans_pause());
    EXPECT_TRUE(std::chrono::steady_clock::now() - began < std::chrono::seconds(5));
    EXPECT_FALSE(background_scans_are_paused());
    std::thread chip([&] { lets_go.open(); });
    EXPECT_TRUE(background_scans_pause());
    EXPECT_TRUE(is_free(scanner));
    chip.join();
    desktop.join();
}

TEST(paused_scans_stay_away_while_two_tasks_go_on_asking)
{
    const InsideTheLoop ui_thread;
    FakeRadio radio;
    SharedScanner scanner(radio);
    std::atomic<int> starts{ 0 };
    std::atomic<bool> is_closing{ false };
    radio.during_start = [&] { starts++; };
    const auto scan_again_and_again = [&] {
        while (!is_closing) {
            scan_in_the_background(scanner);
            std::this_thread::yield();
        }
    };
    std::thread desktop(scan_again_and_again), sentinel(scan_again_and_again);
    int scanned_in_a_pause = 0;
    for (int round = 0; round < 15; round++) {
        const int before = starts;
        while (starts == before) std::this_thread::yield();
        EXPECT_TRUE(background_scans_pause());
        const int at_the_pause = starts;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        if (starts != at_the_pause || !is_free(scanner)) scanned_in_a_pause++;
        background_scans_resume();
    }
    is_closing = true;
    EXPECT_TRUE(background_scans_pause());
    desktop.join();
    sentinel.join();
    EXPECT_EQ(scanned_in_a_pause, 0);
}
#endif
