#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_tracker_test.cpp
 * @brief Host tests for MemoryTracker: the parts together, on a clock and a heap the test sets.
 */
#include "tools/host_test.h"

#include "temporary_folder.h"
#include "tracker_bench.h"

#include <algorithm>

TEST(tracker_names_the_app_that_was_open_when_an_allocation_failed)
{
    TrackerBench watch;
    watch.run_for(2000);
    watch.tracker.app_opened("BLE Scanner", probe());
    watch.fail(4096);
    watch.tracker.app_closed();                          /* before the next look at the ring */
    watch.fail(64);
    watch.run_for(1100);

    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.failures.size(), 2u);
    EXPECT_STREQ(memory.failures[0].app, "BLE Scanner");
    EXPECT_EQ(memory.failures[0].ram.free, 50000u);
    EXPECT_STREQ(memory.failures[1].app, "");
    EXPECT_EQ(memory.apps[0].failures, 1u);
    EXPECT_EQ(watch.heard.lines.size(), 2u);
    EXPECT_STREQ(watch.heard.lines[0].c_str(),
                 "alloc failed: 4096 bytes caps=0x804 in heap_caps_malloc task='wifi' app='BLE Scanner' at 2000 ms "
                 "free_internal=50000 largest_internal=30000");
}

TEST(tracker_does_not_blame_an_app_for_a_failure_before_it_opened)
{
    TrackerBench watch;
    watch.fail(4096);
    watch.tracker.app_opened("NFC", probe());
    watch.tracker.app_refused();
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_STREQ(memory.failures[0].app, "");
    EXPECT_EQ(memory.apps[0].failures, 0u);
}

TEST(tracker_gives_a_refused_app_its_failures_and_no_later_ones)
{
    TrackerBench watch;
    watch.run_for(100);
    watch.tracker.app_opened("BLE Scanner", probe());
    watch.fail(20480);                                   /* why it is refused */
    watch.tracker.app_refused();
    watch.fail(64);
    watch.run_for(2000);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.failures.size(), 2u);
    EXPECT_STREQ(memory.failures[0].app, "BLE Scanner");
    EXPECT_STREQ(memory.failures[1].app, "");
    EXPECT_EQ(memory.apps[0].failures, 1u);
}

TEST(tracker_finds_a_leak_of_one_kilobyte)
{
    TrackerBench watch;
    watch.run_for(2000);
    watch.tracker.app_opened("NFC", probe());
    s_ram.free = 20000;
    watch.run_for(500);
    watch.tracker.app_closed();
    s_ram.free = 50000 - 1024;
    EXPECT_FALSE(watch.tracker.at_rest());
    watch.run_for(1200);
    EXPECT_TRUE(watch.tracker.at_rest());
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.apps[0].counted, 1u);
    EXPECT_EQ(memory.apps[0].last_free, -1024);
}

TEST(tracker_warns_once_per_fall)
{
    TrackerBench watch;
    watch.run_for(3000);
    EXPECT_TRUE(watch.heard.low.empty());
    s_ram.largest = 12000;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    EXPECT_EQ(watch.heard.low[0], 12000u);
}

TEST(tracker_samples_once_a_minute)
{
    TrackerBench watch;
    watch.run_for(3 * 60 * 1000 + 100);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 4u);        /* at 0, 1, 2 and 3 minutes */
}

TEST(tracker_samples_show_a_night_of_sleep_as_a_gap)
{
    constexpr uint32_t kNight = 8 * 3600;
    TrackerBench watch;
    watch.run_for(61000);                                /* at 0 and 60 s, then the loop stands still */
    watch.now_ms = 60000 + kNight * 1000;
    watch.run_for(61000);
    const MemorySnapshot memory = watch.tracker.snapshot();
    std::vector<uint32_t> at_s;
    for (const RamSample &sample : memory.history) at_s.push_back(sample.at_s);
    EXPECT_TRUE(at_s == (std::vector<uint32_t>{ 0, 60, 60 + kNight, 120 + kNight }));
    EXPECT_EQ(memory.uptime_s, 120 + kNight);
}

TEST(tracker_keeps_the_last_failures_and_reports_the_dropped)
{
    TrackerBench watch;
    for (size_t i = 0; i < 20; i++) watch.fail(i);
    watch.run_for(1000);
    watch.fail(500);
    watch.run_for(1100);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.failures.size(), 16u);
    EXPECT_EQ(memory.failures.front().allocation.size, 5u);
    EXPECT_EQ(memory.failures.back().allocation.size, 500u);
    EXPECT_EQ(memory.dropped, 4u);
}

TEST(tracker_writes_failures_down_but_spares_the_flash_from_a_storm)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    TrackerBench watch;
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    for (int second = 0; second < 30; second++) {
        watch.fail(4096);
        watch.run_for(1000);
    }
    const std::string first_minute = contents_of(current);
    EXPECT_EQ(std::count(first_minute.begin(), first_minute.end(), '\n'), 16);
    EXPECT_EQ(watch.heard.lines.size(), 30u);
    watch.run_for(31000);
    watch.fail(777);                                     /* the next minute writes again */
    watch.run_for(1100);
    EXPECT_TRUE(contents_of(current).find("alloc failed: 777 bytes") != std::string::npos);
}

TEST(tracker_leaves_a_failure_that_comes_from_writing_one_down_for_the_next_look)
{
    TrackerBench watch;
    watch.heard.at_line = [&] { watch.fail(2); };
    watch.fail(4096);
    watch.run_for(5000);                                 /* it looks 5 times */
    EXPECT_EQ(watch.heard.lines.size(), 5u);
    watch.tracker.app_opened("NFC", probe());
    EXPECT_EQ(watch.heard.lines.size(), 6u);
}

TEST(tracker_takes_one_ring_at_a_time_from_a_task_that_never_stops_failing)
{
    TrackerBench watch;
    s_at_look = [&] { watch.fail(1); };
    watch.tracker.poll(0);
    EXPECT_EQ(watch.heard.lines.size(), FailureRing::kSlots);
    watch.tracker.app_opened("NFC", s_ram);
    EXPECT_EQ(watch.heard.lines.size(), 2 * FailureRing::kSlots);
}

TEST(tracker_with_nothing_recorded_gives_an_empty_snapshot)
{
    TrackerBench watch;
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.now.free, 50000u);
    EXPECT_TRUE(memory.failures.empty() && memory.apps.empty() && memory.history.empty());
    EXPECT_EQ(memory.dropped, 0u);
}

TEST(tracker_samples_every_minute_and_with_the_right_time_across_the_clock_wrapping_around)
{
    constexpr uint64_t kDay = 24 * 3600 * 1000, kWrap = 1ull << 32;      /* after 49.7 days */
    TrackerBench watch;
    for (uint64_t ms = 0; ms < kWrap - kDay; ms += kDay) watch.tracker.poll((uint32_t)ms);
    const size_t days = watch.tracker.snapshot().history.size();
    for (uint64_t ms = kWrap - 90000; ms < kWrap + 120000; ms += 30000) watch.tracker.poll((uint32_t)ms);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.history.size(), days + 4);
    constexpr uint32_t kFirst = (uint32_t)((kWrap - 90000) / 1000);
    for (uint32_t i = 0; i < 4; i++) EXPECT_EQ(memory.history[days + i].at_s, kFirst + 60 * i);
    EXPECT_EQ(memory.uptime_s, kFirst + 180);
}

TEST(tracker_waits_a_full_minute_after_the_clock_jumped_back)
{
    TrackerBench watch;
    watch.tracker.poll(10 * 60000);
    watch.tracker.poll(5000);
    watch.tracker.poll(5000 + 59999);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 1u);
    watch.tracker.poll(5000 + 60000);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 2u);
}

TEST(tracker_warns_about_a_small_block_although_much_is_free)
{
    TrackerBench watch;
    s_ram = { 200000, 19999 };
    watch.run_for(100);
    EXPECT_EQ(watch.heard.low.size(), 1u);
}

TEST(tracker_warns_again_after_a_recovery)
{
    TrackerBench watch;
    for (int fall = 0; fall < 2; fall++) {
        s_ram.largest = 12000;
        watch.run_for(4000);
        s_ram.largest = 30000;
        watch.run_for(4000);
    }
    EXPECT_EQ(watch.heard.low.size(), 2u);
}

TEST(tracker_writes_a_burst_to_the_file_in_one_go)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log"), previous = folder.file("fail-previous.log");
    TrackerBench watch;
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    const std::string before(16 * 1024 - 1000, 'x');     /* room for a few lines, not for a burst */
    FILE *const file = fopen(current.c_str(), "w");
    fputs((before + "\n").c_str(), file);
    fclose(file);
    for (size_t i = 0; i < 16; i++) watch.fail(1000 + i);
    watch.run_for(100);
    EXPECT_TRUE(contents_of(previous) == before + "\n");
    const std::string burst = contents_of(current);
    EXPECT_EQ(std::count(burst.begin(), burst.end(), '\n'), 16);
    EXPECT_TRUE(burst.find("alloc failed: 1000 bytes") == 0 && burst.back() == '\n');
    EXPECT_TRUE(burst.find("\nalloc failed: 1015 bytes") != std::string::npos);
}

TEST(tracker_shares_the_lines_of_a_minute_between_bursts)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    TrackerBench watch;
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    for (size_t i = 1; i <= 20; i++) {
        watch.fail(i);
        if (i == 10) watch.run_for(1000);
    }
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 20u);
    const std::vector<size_t> written = sizes_in(contents_of(current));
    EXPECT_EQ(written.size(), 16u);
    EXPECT_EQ(written.back(), 16u);
}

TEST(tracker_goes_on_when_failures_cannot_be_written)
{
    TrackerBench watch;
    watch.tracker.keep_failures_in("/no/such/folder/fail");
    watch.fail(4096);
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 1u);
    EXPECT_EQ(watch.tracker.snapshot().failures.size(), 1u);
}

#endif /* LIFECYCLE_HOST_TEST */
