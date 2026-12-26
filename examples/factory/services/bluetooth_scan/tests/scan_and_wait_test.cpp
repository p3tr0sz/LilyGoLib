#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scan_and_wait_test.cpp
 * @brief Host tests for a scan that a task waits for. The radio does everything during start(), so nothing waits.
 */
#include "tools/host_test.h"

#include "core/memory/tests/allocation_control.h"
#include "fake_radio.h"
#include "services/bluetooth_scan/scan_and_wait.h"

#include <thread>

namespace {

const ScanWaits NO_WAIT = { std::chrono::milliseconds(1), std::chrono::milliseconds(1) };

BluetoothScanSettings short_scan()
{
    BluetoothScanSettings settings;
    settings.duration_ms = 1;
    return settings;
}

struct Bench {
    FakeRadio radio;
    SharedScanner scanner{ radio };
    std::vector<StoredReport> found;

    WaitedScan scan(const BluetoothScanSettings &settings = short_scan())
    {
        return scan_and_wait(scanner, settings, found, NO_WAIT);
    }
    void hear(BluetoothReport report) { radio.events->radio_heard(radio.scan, report); }
};

}   // namespace

TEST(scan_and_wait_returns_what_was_heard)
{
    Bench bench;
    bench.radio.during_start = [&] {
        bench.radio.hear(1);
        bench.radio.hear(2);
        bench.radio.end();
    };
    EXPECT_TRUE(bench.scan() == WaitedScan::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
    EXPECT_EQ(bench.found[1].address[5], 2);
    EXPECT_EQ(bench.radio.log, "start ");
}

TEST(scan_and_wait_keeps_the_last_report_of_a_device_with_its_bytes)
{
    Bench bench;
    bench.radio.during_start = [&] {
        uint8_t name[] = { 2, 0x09, 'A' };
        BluetoothReport report = report_of(1, -60);
        bench.hear(report);
        report.rssi = -40;
        report.is_connectable = true;
        report.data = name;
        report.length = sizeof(name);
        bench.hear(report);
        report.address_type = 1;                /* another device */
        bench.hear(report);
        name[2] = 'x';                          /* only valid during the call */
        bench.radio.end();
    };
    EXPECT_TRUE(bench.scan() == WaitedScan::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
    EXPECT_EQ(bench.found[0].rssi, -40);
    EXPECT_TRUE(bench.found[0].is_connectable);
    EXPECT_TRUE(bench.found[0].advertisement().name() == "A");
}

TEST(scan_and_wait_cuts_a_very_long_advertisement)
{
    Bench bench;
    const std::vector<uint8_t> bytes(1650, 0);
    bench.radio.during_start = [&] {
        BluetoothReport report = report_of(1);
        report.data = bytes.data();
        report.length = bytes.size();
        bench.hear(report);
        bench.radio.end();
    };
    EXPECT_TRUE(bench.scan() == WaitedScan::Complete);
    EXPECT_EQ((size_t)bench.found[0].length, StoredReport::MOST_BYTES);
}

TEST(scan_and_wait_keeps_no_more_devices_than_asked)
{
    Bench bench;
    BluetoothScanSettings settings = short_scan();
    settings.most_devices = 3;
    bench.radio.during_start = [&] {
        for (uint8_t i = 1; i <= 4; i++) bench.radio.hear(i);
        bench.radio.hear(2);
        bench.radio.end();
    };
    EXPECT_TRUE(bench.scan(settings) == WaitedScan::Complete);
    EXPECT_EQ(bench.found.size(), 3u);
}

TEST(scan_and_wait_empties_the_list_first)
{
    Bench bench;
    bench.found.resize(5);
    bench.radio.during_start = [&] { bench.radio.end(); };
    EXPECT_TRUE(bench.scan() == WaitedScan::Complete);
    EXPECT_TRUE(bench.found.empty());
}

TEST(scan_and_wait_returns_early_with_what_it_has_when_the_app_takes_over)
{
    Bench bench;
    FakeListener app;
    bench.radio.during_start = [&] {
        bench.radio.hear(1);
        bench.radio.end(ScanEnd::TakenOver);
    };
    EXPECT_TRUE(bench.scan() == WaitedScan::TakenOver);
    EXPECT_EQ(bench.found.size(), 1u);
}

TEST(scan_and_wait_fails_when_the_scan_is_interrupted_or_bluetooth_is_off_or_refuses)
{
    Bench bench;
    for (const ScanEnd early : { ScanEnd::Interrupted, ScanEnd::BluetoothOff }) {
        bench.radio.during_start = [&] { bench.radio.end(early); };
        EXPECT_TRUE(bench.scan() == WaitedScan::Failed);
    }
    bench.radio.during_start = nullptr;
    for (const ScanStart refused : { ScanStart::BluetoothOff, ScanStart::Failed }) {
        bench.radio.result = refused;
        EXPECT_TRUE(bench.scan() == WaitedScan::Failed);
    }
    bench.radio.is_built_in = false;
    EXPECT_TRUE(bench.scan() == WaitedScan::Failed);
}

TEST(scan_and_wait_stops_a_scan_whose_end_never_comes)
{
    Bench bench;
    EXPECT_TRUE(bench.scan() == WaitedScan::Failed);
    EXPECT_EQ(bench.radio.log, "start cancel ");
    bench.radio.hear(1);
    EXPECT_TRUE(bench.found.empty());
}

TEST(scan_and_wait_gives_up_when_the_scanner_stays_busy)
{
    Bench bench;
    FakeListener app;
    bench.scanner.start(for_the_app(), app);
    EXPECT_TRUE(bench.scan() == WaitedScan::Failed);
    bench.radio.hear(1);
    EXPECT_EQ(app.log, "1 ");
}

TEST(scan_and_wait_starts_once_the_other_scan_is_over)
{
    Bench bench;
    FakeListener app;
    bench.scanner.start(for_the_app(), app);
    bench.radio.during_start = [&] { bench.radio.end(); };
    std::thread bluetooth([&] { bench.radio.end(); });
    ScanWaits waits;
    EXPECT_TRUE(scan_and_wait(bench.scanner, short_scan(), bench.found, waits) == WaitedScan::Complete);
    bluetooth.join();
    EXPECT_EQ(app.log, "finished ");
}

TEST(scan_and_wait_ends_its_scan_when_it_has_to)
{
    Bench bench;
    bool has_to_end = false;
    BluetoothScanSettings settings;
    settings.duration_ms = 20000;
    bench.radio.during_start = [&] {
        bench.radio.hear(1);
        has_to_end = true;
    };
    EXPECT_TRUE(scan_and_wait(bench.scanner, settings, bench.found, ScanWaits(), [&] { return has_to_end; }) ==
                WaitedScan::Failed);
    EXPECT_EQ(bench.radio.log, "start cancel ");
}

TEST(scan_and_wait_starts_nothing_when_it_has_to_end_before_its_turn)
{
    Bench bench;
    FakeListener app;
    bench.scanner.start(for_the_app(), app);
    int looks = 0;
    EXPECT_TRUE(scan_and_wait(bench.scanner, short_scan(), bench.found, ScanWaits(), [&] { return ++looks == 3; }) ==
                WaitedScan::Failed);
    EXPECT_EQ(looks, 3);
    EXPECT_EQ(bench.radio.log, "start ");
    bench.radio.hear(1);
    EXPECT_EQ(app.log, "1 ");
}

TEST(scan_and_wait_starts_nothing_when_its_turn_comes_but_it_has_to_end)
{
    Bench bench;
    FakeListener app;
    bench.scanner.start(for_the_app(), app);
    int looks = 0;
    const WaitedScan end = scan_and_wait(bench.scanner, short_scan(), bench.found, ScanWaits(), [&] {
        if (++looks == 2) bench.scanner.stop(app);
        return looks == 3;
    });
    EXPECT_TRUE(end == WaitedScan::Failed);
    EXPECT_EQ(bench.radio.log, "start cancel ");
}

TEST(scan_and_wait_that_need_not_end_hears_everything)
{
    Bench bench;
    int looks = 0;
    bench.radio.during_start = [&] {
        bench.radio.hear(1);
        bench.radio.end();
    };
    EXPECT_TRUE(scan_and_wait(bench.scanner, short_scan(), bench.found, NO_WAIT, [&] { return ++looks < 0; }) ==
                WaitedScan::Complete);
    EXPECT_TRUE(looks > 0);
    EXPECT_EQ(bench.found.size(), 1u);
}

TEST(scan_and_wait_without_memory_starts_nothing)
{
    Bench bench;
    WaitedScan result;
    {
        NoMemory no_memory;
        result = bench.scan();
    }
    EXPECT_TRUE(result == WaitedScan::Failed);
    EXPECT_EQ(bench.radio.log, "");
}

TEST(scan_and_wait_takes_no_memory_while_it_hears)
{
    Bench bench;
    size_t taken = 1;
    bench.radio.during_start = [&] {
        AllocationCount allocations;
        for (uint8_t i = 1; i <= 64; i++) bench.radio.hear(i);
        taken = allocations.so_far();
        bench.radio.end();
    };
    EXPECT_TRUE(bench.scan() == WaitedScan::Complete);
    EXPECT_EQ(taken, 0u);
    EXPECT_EQ(bench.found.size(), 64u);
}
#endif
