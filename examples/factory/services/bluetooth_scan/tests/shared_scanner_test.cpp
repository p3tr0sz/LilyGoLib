#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_scanner_test.cpp
 * @brief Host tests for who may scan and who hears what, one event after another. With several tasks at once:
 *        shared_scanner_threads_test.cpp.
 */
#include "tools/host_test.h"

#include "fake_radio.h"

namespace {

struct Bench {
    FakeRadio radio;
    SharedScanner scanner{ radio };
    FakeListener app, background;

    ScanStart start_app() { return scanner.start(for_the_app(), app); }
    ScanStart start_background() { return scanner.start(BluetoothScanSettings(), background); }
};

}   // namespace

TEST(shared_scanner_tells_the_listener_until_the_scan_ends)
{
    Bench bench;
    EXPECT_TRUE(bench.start_app() == ScanStart::Started);
    bench.radio.hear(1);
    bench.radio.hear(2);
    bench.radio.end();
    bench.radio.hear(3);
    bench.radio.end();
    EXPECT_EQ(bench.app.log, "1 2 finished ");
    EXPECT_EQ(bench.radio.log, "start ");
}

TEST(shared_scanner_passes_the_settings_on)
{
    Bench bench;
    BluetoothScanSettings settings = for_the_app();
    settings.mode = ScanMode::Passive;
    settings.duration_ms = 1234;
    bench.scanner.start(settings, bench.app);
    EXPECT_TRUE(bench.radio.settings.mode == ScanMode::Passive);
    EXPECT_EQ(bench.radio.settings.duration_ms, 1234u);
}

TEST(shared_scanner_says_nothing_more_after_stop)
{
    Bench bench;
    bench.start_app();
    bench.scanner.stop(bench.app);
    bench.radio.hear(1);
    bench.radio.end();
    EXPECT_EQ(bench.app.log, "");
    EXPECT_EQ(bench.radio.log, "start cancel ");
}

TEST(shared_scanner_stop_does_nothing_for_who_does_not_scan)
{
    Bench bench;
    bench.scanner.stop(bench.app);
    EXPECT_EQ(bench.radio.log, "");
    bench.start_app();
    bench.scanner.stop(bench.background);
    bench.radio.hear(1);
    EXPECT_EQ(bench.app.log, "1 ");
    bench.scanner.stop(bench.app);
    bench.scanner.stop(bench.app);
    EXPECT_EQ(bench.radio.log, "start cancel ");
}

TEST(shared_scanner_stop_after_the_end_leaves_the_radio_alone)
{
    Bench bench;
    bench.start_app();
    bench.radio.end();
    bench.scanner.stop(bench.app);
    EXPECT_EQ(bench.radio.log, "start ");
}

TEST(shared_scanner_refuses_the_background_while_another_scan_runs)
{
    Bench bench;
    bench.start_app();
    EXPECT_TRUE(bench.start_background() == ScanStart::Busy);
    bench.radio.hear(1);
    EXPECT_EQ(bench.app.log, "1 ");
    EXPECT_EQ(bench.background.log, "");
    bench.radio.end();
    EXPECT_TRUE(bench.start_background() == ScanStart::Started);
    FakeListener second;
    EXPECT_TRUE(bench.scanner.start(BluetoothScanSettings(), second) == ScanStart::Busy);
}

TEST(shared_scanner_refuses_a_second_listener_of_the_open_app)
{
    Bench bench;
    bench.start_app();
    FakeListener second;
    EXPECT_TRUE(bench.scanner.start(for_the_app(), second) == ScanStart::Busy);
    bench.radio.hear(1);
    EXPECT_EQ(bench.app.log, "1 ");
    EXPECT_EQ(second.log, "");
    EXPECT_EQ(bench.radio.log, "start ");
}

TEST(shared_scanner_gives_the_app_the_radio_and_tells_the_background_once)
{
    Bench bench;
    bench.start_background();
    bench.radio.hear(1);
    const uint32_t old_scan = bench.radio.scan;
    EXPECT_TRUE(bench.start_app() == ScanStart::Started);
    bench.radio.hear_in(old_scan, 2);
    bench.radio.events->radio_ended(old_scan, ScanEnd::Finished);
    bench.radio.hear(3);
    EXPECT_EQ(bench.background.log, "1 taken over ");
    EXPECT_EQ(bench.app.log, "3 ");
    EXPECT_EQ(bench.radio.log, "start cancel start ");
    bench.scanner.stop(bench.background);
    bench.radio.hear(4);
    EXPECT_EQ(bench.app.log, "3 4 ");
}

TEST(shared_scanner_starts_again_for_the_same_listener_without_an_end)
{
    Bench bench;
    bench.start_app();
    const uint32_t old_scan = bench.radio.scan;
    bench.start_app();
    bench.radio.events->radio_ended(old_scan, ScanEnd::Finished);
    bench.radio.hear(1);
    EXPECT_EQ(bench.app.log, "1 ");
    EXPECT_EQ(bench.radio.log, "start cancel start ");
}

TEST(shared_scanner_starts_again_for_the_same_background_listener)
{
    Bench bench;
    bench.start_background();
    EXPECT_TRUE(bench.start_background() == ScanStart::Started);
    EXPECT_EQ(bench.background.log, "");
}

/* The old scan reports while the radio is being cancelled: it must not reach the next listener. */
TEST(shared_scanner_drops_what_the_old_scan_reports_while_it_is_cancelled)
{
    Bench bench;
    bench.start_background();
    const uint32_t old_scan = bench.radio.scan;
    bench.radio.during_cancel = [&] {
        bench.radio.hear_in(old_scan, 9);
        bench.radio.events->radio_ended(old_scan, ScanEnd::Finished);
    };
    bench.start_app();
    EXPECT_EQ(bench.background.log, "taken over ");
    EXPECT_EQ(bench.app.log, "");
}

TEST(shared_scanner_reports_can_come_before_start_returns)
{
    Bench bench;
    bench.radio.during_start = [&] {
        bench.radio.hear(1);
        bench.radio.end();
    };
    EXPECT_TRUE(bench.start_app() == ScanStart::Started);
    EXPECT_EQ(bench.app.log, "1 finished ");
    EXPECT_TRUE(bench.scanner.wait_until_free(std::chrono::milliseconds(0)));
}

TEST(shared_scanner_is_free_again_after_a_refused_start)
{
    for (const ScanStart refused : { ScanStart::Failed, ScanStart::BluetoothOff }) {
        Bench bench;
        bench.radio.result = refused;
        EXPECT_TRUE(bench.start_app() == refused);
        bench.radio.hear(1);
        bench.radio.end();
        EXPECT_EQ(bench.app.log, "");
        bench.radio.result = ScanStart::Started;
        EXPECT_TRUE(bench.start_background() == ScanStart::Started);
    }
}

TEST(shared_scanner_still_tells_the_background_when_the_app_then_fails_to_start)
{
    Bench bench;
    bench.start_background();
    bench.radio.result = ScanStart::Failed;
    EXPECT_TRUE(bench.start_app() == ScanStart::Failed);
    EXPECT_EQ(bench.background.log, "taken over ");
}

TEST(shared_scanner_tells_how_a_scan_ended_early)
{
    Bench bench;
    bench.start_app();
    bench.radio.end(ScanEnd::Interrupted);
    EXPECT_EQ(bench.app.log, "interrupted ");
    EXPECT_TRUE(bench.start_app() == ScanStart::Started);
    bench.radio.end(ScanEnd::BluetoothOff);
    EXPECT_EQ(bench.app.log, "interrupted bluetooth off ");
}

TEST(shared_scanner_without_a_radio_never_touches_it)
{
    Bench bench;
    bench.radio.is_built_in = false;
    EXPECT_FALSE(bench.scanner.is_in_this_build());
    EXPECT_TRUE(bench.start_app() == ScanStart::NotInThisBuild);
    bench.scanner.stop(bench.app);
    EXPECT_EQ(bench.radio.log, "");
}

TEST(shared_scanner_waits_until_free_only_as_long_as_asked)
{
    Bench bench;
    EXPECT_TRUE(bench.scanner.wait_until_free(std::chrono::milliseconds(0)));
    bench.start_app();
    EXPECT_FALSE(bench.scanner.wait_until_free(std::chrono::milliseconds(1)));
    bench.scanner.stop(bench.app);
    EXPECT_TRUE(bench.scanner.wait_until_free(std::chrono::milliseconds(0)));
}

#endif
