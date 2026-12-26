#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scanner_closing_test.cpp
 * @brief The scanner is closed in every state it can be in, and works while the Bluetooth task does. It and its memory
 *        are on the heap, so the sanitizers see every use after that.
 */
#include "scanner_fixture.h"

#include "tools/host_test.h"

#include <atomic>
#include <thread>

using namespace ble_scan;

/* Closes it, and then a device is heard and a scan ends: nobody may be told. */
template <typename Prepare> static void expect_closes(Prepare prepare, ScanStart first = ScanStart::Started)
{
    auto open = std::make_unique<OpenScanner>(ScanOptions(), first);
    prepare(*open);
    open->scanner.reset();
    EXPECT_FALSE(open->bluetooth.is_scanning());
    open->bluetooth.hear(1, "Late");
    open->bluetooth.end();
}

TEST(ble_scanner_closes_when_just_opened_and_while_scanning)
{
    expect_closes([](OpenScanner &) {});
    expect_closes([](OpenScanner &open) {
        open.bluetooth.hear(1, "Lamp");
        open.run(2000);
    });
}

TEST(ble_scanner_closes_when_it_was_never_opened)
{
    FakeMemory memory;
    FakeBluetooth bluetooth;
    FakeStore store;
    { Scanner scanner({ bluetooth, store, [] { return fake_now(); }, memory.get(), Letters::Latin }); }
    EXPECT_EQ(bluetooth.log, "");
}

TEST(ble_scanner_closes_between_scans_and_with_an_end_nobody_has_seen)
{
    expect_closes([](OpenScanner &open) { open.finish_scan(); });
    expect_closes([](OpenScanner &open) { open.bluetooth.end(); });
}

TEST(ble_scanner_closes_after_a_failed_start_and_without_bluetooth)
{
    expect_closes([](OpenScanner &) {}, ScanStart::Failed);
    expect_closes([](OpenScanner &open) { open.run(1000); }, ScanStart::BluetoothOff);
    expect_closes([](OpenScanner &open) { open.bluetooth.end(ScanEnd::BluetoothLost); });
}

TEST(ble_scanner_hears_the_last_report_while_it_closes)
{
    expect_closes([](OpenScanner &open) {
        BluetoothScanListener *listener = open.bluetooth.listener;
        open.bluetooth.during_stop = [listener] { listener->ended(ScanEnd::Finished); };
    });
}

TEST(ble_scanner_opened_again_at_once_knows_nothing_of_the_last_time)
{
    OpenScanner open;
    open.bluetooth.hear(1, "Lamp");
    open.run(500);
    open.scanner.reset();
    open.scanner = std::make_unique<Scanner>(open.parts());
    open.scanner->open();
    open.run(500);
    EXPECT_EQ(open.scanner->shown().all_count, 0u);
    EXPECT_TRUE(open.scanner->is_scanning());
}

namespace {

/* Its own task reports without a pause, and stop() waits for a report under way, like the real one. */
class BusyBluetooth final : public BluetoothScanner {
public:
    BusyBluetooth() : task_([this] { run(); }) {}
    ~BusyBluetooth()
    {
        is_closing_ = true;
        task_.join();
    }

    ScanStart start(const BluetoothScanSettings &, BluetoothScanListener &listener) override
    {
        std::lock_guard<std::mutex> lock(telling_);
        listener_ = &listener;
        return ScanStart::Started;
    }
    void stop(BluetoothScanListener &) override
    {
        std::lock_guard<std::mutex> lock(telling_);
        listener_ = nullptr;
    }
    bool wait_until_free(std::chrono::milliseconds) override { return true; }
    bool is_in_this_build() const override { return true; }

private:
    void run()
    {
        for (uint32_t round = 0; !is_closing_; round++) {
            BluetoothReport report;
            report.address[5] = static_cast<uint8_t>(round);
            report.rssi = static_cast<int8_t>(-30 - round % 60);
            std::this_thread::yield();
            std::lock_guard<std::mutex> lock(telling_);
            if (!listener_) continue;
            if (round % 50 < 49) {
                listener_->heard(report);
            } else {
                listener_->ended(ScanEnd::Finished);
                listener_ = nullptr;
            }
        }
    }

    std::mutex telling_;
    BluetoothScanListener *listener_ = nullptr;
    std::atomic<bool> is_closing_{ false };
    std::thread task_;
};

}   // namespace

/* The last device and the end come in the middle of a tick: as soon as it has looked at the clock. */
TEST(ble_scanner_status_counts_a_device_heard_just_before_the_end)
{
    static std::atomic<bool> is_tick_running;
    for (int round = 0; round < 300; round++) {
        is_tick_running = false;
        FakeMemory memory;
        FakeBluetooth bluetooth;
        FakeStore store;
        store.options = all_devices();
        Scanner scanner({ bluetooth, store, [] { return is_tick_running = true, uint32_t(1000); }, memory.get(), Letters::Latin });
        scanner.open();
        for (uint8_t i = 0; i < 40; i++) bluetooth.hear(i);
        is_tick_running = false;
        std::thread bluetooth_task([&bluetooth] {
            while (!is_tick_running) {}
            bluetooth.hear(40);
            bluetooth.end();
        });
        while (scanner.is_scanning()) scanner.tick();
        bluetooth_task.join();
        scanner.tick();
        EXPECT_EQ(std::string(scanner.status().text), std::to_string(scanner.shown().all_count) + " found, 0 named");
    }
}

TEST(ble_scanner_works_and_closes_while_the_bluetooth_task_reports)
{
    fake_now() = 1000;
    BusyBluetooth bluetooth;
    FakeStore store;
    store.options = all_devices();
    for (int round = 0; round < 30; round++) {
        FakeMemory memory;
        auto scanner = std::make_unique<Scanner>(
            ScannerParts{ bluetooth, store, [] { return uint32_t(1000); }, memory.get(), Letters::Latin });
        scanner->open();
        for (int i = 0; i < 20; i++) {
            scanner->tick();
            EXPECT_TRUE(scanner->shown().count <= DeviceList::MOST);
            if (i % 7 == 6) scanner->clear();
            std::this_thread::yield();
        }
    }
}
#endif
