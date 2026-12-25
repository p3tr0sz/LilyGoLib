#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_tracker_test.cpp
 * @brief Host tests for MemoryTracker: the parts together, on a clock and a heap the test sets.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/memory_tracker.h"
#include "temporary_folder.h"
#include "tools/lifecycle_test_platform.h"

#include <algorithm>

static constexpr size_t kRoomToTell = 5000;
static internal_ram_t s_ram;
static internal_ram_t probe(void) { return s_ram; }

namespace {

struct Heard final : MemoryListener {
    std::vector<std::string> lines;
    std::vector<size_t> low;
    bool busy = false;                           /* something else covers the screen */
    int asked = 0;
    void allocation_failed(const char *line) override { lines.push_back(line); }
    bool memory_low(internal_ram_t now) override
    {
        asked++;
        if (busy) return false;
        const std::string text(100, 'x');        /* as a real notice, which is made of strings */
        low.push_back(now.largest);
        return true;
    }
};

struct Watch {
    Heard heard;
    MemoryTracker tracker{probe, heard, { 1000, 20000, 4000, kRoomToTell }};
    uint32_t now_ms = 0;

    Watch() { s_ram = { 50000, 30000 }; }
    void run_for(uint32_t ms)
    {
        for (const uint32_t end = now_ms + ms; now_ms < end; now_ms += 50) tracker.poll(now_ms);
    }
    void fail(size_t size) { tracker.failures().record(size, 0x804, "heap_caps_malloc", "wifi", now_ms); }
};

}  // namespace

TEST(tracker_names_the_app_that_was_open_when_an_allocation_failed)
{
    Watch watch;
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
    Watch watch;
    watch.fail(4096);
    watch.tracker.app_opened("NFC", probe());
    watch.tracker.app_refused();
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_STREQ(memory.failures[0].app, "");
    EXPECT_EQ(memory.apps[0].failures, 0u);
}

TEST(tracker_finds_a_leak_of_one_kilobyte)
{
    Watch watch;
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
    Watch watch;
    watch.run_for(3000);
    EXPECT_TRUE(watch.heard.low.empty());
    s_ram.largest = 12000;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    EXPECT_EQ(watch.heard.low[0], 12000u);
}

TEST(tracker_samples_once_a_minute)
{
    Watch watch;
    watch.run_for(3 * 60 * 1000 + 100);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 4u);        /* at 0, 1, 2 and 3 minutes */
}

TEST(tracker_samples_show_a_night_of_sleep_as_a_gap)
{
    constexpr uint32_t kNight = 8 * 3600;
    Watch watch;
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
    Watch watch;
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
    Watch watch;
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

TEST(tracker_with_nothing_recorded_gives_an_empty_snapshot)
{
    Watch watch;
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.now.free, 50000u);
    EXPECT_TRUE(memory.failures.empty() && memory.apps.empty() && memory.history.empty());
    EXPECT_EQ(memory.dropped, 0u);
}

TEST(tracker_samples_every_minute_across_the_clock_wrapping_around)
{
    Watch watch;
    for (uint32_t minute = 0; minute < 4; minute++) {
        watch.tracker.poll(UINT32_MAX - 90000 + minute * 60000);
        watch.tracker.poll(UINT32_MAX - 90000 + minute * 60000 + 30000);
    }
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 4u);
}

TEST(tracker_waits_a_full_minute_after_the_clock_jumped_back)
{
    Watch watch;
    watch.tracker.poll(10 * 60000);
    watch.tracker.poll(5000);
    watch.tracker.poll(5000 + 59999);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 1u);
    watch.tracker.poll(5000 + 60000);
    EXPECT_EQ(watch.tracker.snapshot().history.size(), 2u);
}

TEST(tracker_warns_about_a_small_block_although_much_is_free)
{
    Watch watch;
    s_ram = { 200000, 19999 };
    watch.run_for(100);
    EXPECT_EQ(watch.heard.low.size(), 1u);
}

TEST(tracker_warns_again_after_a_recovery)
{
    Watch watch;
    for (int fall = 0; fall < 2; fall++) {
        s_ram.largest = 12000;
        watch.run_for(4000);
        s_ram.largest = 30000;
        watch.run_for(4000);
    }
    EXPECT_EQ(watch.heard.low.size(), 2u);
}

TEST(tracker_without_memory_writes_the_failure_down_once_there_is_some)
{
    Watch watch;
    watch.tracker.app_opened("NFC", probe());
    watch.fail(4096);
    {
        const NoMemory none;
        watch.run_for(5000);
        EXPECT_FALSE(none.would_restart());
    }
    EXPECT_TRUE(watch.heard.lines.empty());
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 1u);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.apps[0].failures, 1u);
    EXPECT_EQ(memory.failures.size(), 1u);
    EXPECT_STREQ(memory.failures[0].app, "NFC");
}

TEST(tracker_counts_failures_it_has_no_memory_to_write_down_as_dropped)
{
    Watch watch;
    for (size_t i = 0; i < 5; i++) watch.fail(4096);     /* with no app open, so in no app's count either */
    {
        const NoMemory none;
        watch.run_for(3000);
        EXPECT_EQ(watch.tracker.failures().dropped(), 0u);       /* they wait, until the open app changes */
        watch.tracker.app_opened("NFC", probe());
        EXPECT_FALSE(none.would_restart());
    }
    watch.run_for(3000);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_TRUE(memory.failures.empty() && memory.apps.empty());
    EXPECT_EQ(memory.dropped, 5u);
}

TEST(tracker_without_memory_still_counts_the_failures_of_an_app_that_closes)
{
    Watch watch;
    watch.tracker.app_opened("NFC", probe());
    for (size_t i = 0; i < 20; i++) watch.fail(4096);    /* 4 of them too fast for the ring */
    {
        const NoMemory none;
        watch.tracker.app_closed();
        EXPECT_FALSE(none.would_restart());
    }
    watch.run_for(1100);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.apps[0].failures, 16u);
    EXPECT_TRUE(memory.failures.empty());
    EXPECT_EQ(memory.dropped, 20u);
}

TEST(tracker_opens_and_closes_an_app_it_has_no_memory_for)
{
    Watch watch;
    const NoMemory none;
    watch.tracker.app_opened("NFC", probe());
    watch.fail(4096);
    watch.run_for(3000);
    watch.tracker.app_closed();
    watch.run_for(3000);
    EXPECT_FALSE(none.would_restart());
}

TEST(tracker_writes_a_burst_to_the_file_in_one_go)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log"), previous = folder.file("fail-previous.log");
    Watch watch;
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

TEST(tracker_takes_no_more_room_for_a_burst_of_failures_than_it_asks_for)
{
    constexpr size_t kRoom = 12 * 1024;
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    Watch watch;
    for (size_t i = 0; i < 16; i++) watch.fail(SIZE_MAX);
    watch.run_for(1100);                                 /* the list of the last failures has its size now */
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    watch.heard.lines.clear();
    watch.heard.lines.reserve(16);
    test_platform_set_room(MemoryKind::kAny, kRoom - 1);
    for (size_t i = 0; i < 16; i++) watch.fail(SIZE_MAX);
    watch.run_for(60000);
    EXPECT_TRUE(watch.heard.lines.empty());
    test_platform_set_room(MemoryKind::kAny, kRoom);
    const PeakMemory peak;
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 16u);
    const std::string written = contents_of(current);
    EXPECT_EQ(std::count(written.begin(), written.end(), '\n'), 16);
    size_t kept_by_the_test = 0;
    for (const std::string &line : watch.heard.lines) kept_by_the_test += line.capacity() + 1;
    EXPECT_TRUE(peak.so_far() - kept_by_the_test <= kRoom);
    test_platform_set_room(MemoryKind::kAny, SIZE_MAX);
}

TEST(tracker_goes_on_when_failures_cannot_be_written)
{
    Watch watch;
    watch.tracker.keep_failures_in("/no/such/folder/fail");
    watch.fail(4096);
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 1u);
    EXPECT_EQ(watch.tracker.snapshot().failures.size(), 1u);
}

TEST(tracker_repeats_a_low_memory_notice_that_found_no_memory_until_it_was_given)
{
    Watch watch;
    s_ram.largest = 12000;
    {
        const NoMemory none;
        watch.run_for(10000);
        EXPECT_FALSE(none.would_restart());
    }
    EXPECT_TRUE(watch.heard.low.empty());
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
}

TEST(tracker_repeats_a_low_memory_notice_that_could_not_be_shown_until_it_was)
{
    Watch watch;
    s_ram.largest = 12000;
    watch.heard.busy = true;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.asked, 5);                     /* every 2 s, not every loop */
    watch.heard.busy = false;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    EXPECT_EQ(watch.heard.asked, 6);
}

TEST(tracker_drops_a_low_memory_notice_that_is_no_longer_true)
{
    Watch watch;
    s_ram.largest = 12000;
    watch.heard.busy = true;
    watch.run_for(3000);
    s_ram.largest = 30000;
    watch.heard.busy = false;
    watch.run_for(3000);
    EXPECT_TRUE(watch.heard.low.empty());
}

TEST(tracker_does_not_tell_about_low_memory_before_there_is_room_for_the_popup)
{
    Watch watch;
    s_ram.largest = 12000;
    test_platform_set_room(MemoryKind::kPsram, kRoomToTell - 1);      /* strings would still fit elsewhere */
    watch.run_for(10000);
    EXPECT_TRUE(watch.heard.low.empty());
    test_platform_set_room(MemoryKind::kPsram, kRoomToTell);
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    test_platform_set_room(MemoryKind::kPsram, SIZE_MAX);
}

#endif /* LIFECYCLE_HOST_TEST */
