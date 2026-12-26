#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_tracker_shortage_test.cpp
 * @brief Host tests for MemoryTracker when there is no memory, or too little, for its own work.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "temporary_folder.h"
#include "core/lifecycle/tests/fake_platform.h"
#include "tracker_bench.h"

#include <algorithm>
#include <optional>

TEST(tracker_writes_every_failure_to_the_file_although_the_log_had_no_memory_for_one)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    TrackerBench watch;
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    int line = 0;
    watch.heard.at_line = [&] {
        if (++line == 4) throw std::bad_alloc();         /* another task took what there was a moment ago */
    };
    for (size_t i = 1; i <= 16; i++) watch.fail(i);
    watch.run_for(3000);
    EXPECT_EQ(sizes_in(contents_of(current)).size(), 16u);
    EXPECT_EQ(watch.heard.lines.size(), 15u);            /* only that line is missing there */
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.failures.size(), 16u);
    EXPECT_EQ(memory.dropped, 0u);
}

/* Whichever allocation is the first that fails, in a pass every second or when the open app changes. */
TEST(tracker_accounts_for_every_failure_wherever_memory_runs_out)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    size_t wrong = 0;
    for (size_t after = 0; after < 300; after++) {
        for (const bool app_opens : { false, true }) {
            remove(current.c_str());
            TrackerBench watch;
            watch.run_for(100);
            watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
            for (size_t i = 1; i <= 16; i++) watch.fail(i);
            {
                const NoMemory none(after);
                app_opens ? watch.tracker.app_opened("NFC", s_ram) : watch.run_for(1000);
            }
            watch.run_for(3000);
            const MemorySnapshot memory = watch.tracker.snapshot();
            const std::vector<size_t> written = sizes_in(contents_of(current));
            const bool once = std::is_sorted(written.begin(), written.end()) &&
                              std::adjacent_find(written.begin(), written.end()) == written.end();
            if (!once || written.size() + memory.dropped != 16 || memory.failures.size() != written.size()) wrong++;
        }
    }
    EXPECT_EQ(wrong, 0u);
}

/* The same over a long time, with memory that comes and goes while failures are taken. */
TEST(tracker_logs_every_failure_once_or_counts_it_as_dropped)
{
    size_t wrong = 0;
    for (uint32_t seed = 1; seed <= 100; seed++) {
        uint32_t x = seed * 2654435761u;
        const auto dice = [&](uint32_t sides) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x % sides; };
        TrackerBench watch;
        s_at_look = [&] { test_platform_set_room(HeapToAsk::kAny, dice(4) ? SIZE_MAX : 0); };
        size_t failed = 0;
        for (int step = 0; step < 100; step++) {
            for (uint32_t i = dice(25); i > 0; i--) watch.fail(++failed);
            if (dice(2)) watch.run_for(50 * dice(80));
            else if (dice(2)) watch.tracker.app_opened("NFC", s_ram);
            else watch.tracker.app_closed();
        }
        s_at_look = nullptr;
        test_platform_set_room(HeapToAsk::kAny, SIZE_MAX);
        watch.run_for(3000);
        std::string log;
        for (const std::string &line : watch.heard.lines) log += line + "\n";
        const std::vector<size_t> logged = sizes_in(log);
        const bool once = std::is_sorted(logged.begin(), logged.end()) &&
                          std::adjacent_find(logged.begin(), logged.end()) == logged.end();
        if (!once || logged.size() + watch.tracker.snapshot().dropped != failed) wrong++;
    }
    EXPECT_EQ(wrong, 0u);
}

TEST(tracker_writes_what_it_kept_later_when_memory_goes_in_between)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    TrackerBench watch;
    watch.run_for(100);
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    watch.fail(1);
    watch.fail(2);
    std::optional<NoMemory> none;
    int looks = 0;
    s_at_look = [&] {
        if (++looks == 2) none.emplace();                /* the first is kept, this is the second */
    };
    watch.tracker.app_opened("NFC", s_ram);
    s_at_look = nullptr;
    EXPECT_FALSE(none->would_restart());
    none.reset();
    EXPECT_TRUE(watch.heard.lines.empty());
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 1u);
    EXPECT_TRUE(sizes_in(contents_of(current)) == std::vector<size_t>{ 1 });
    EXPECT_EQ(watch.tracker.snapshot().dropped, 1u);
}

TEST(tracker_without_memory_writes_the_failure_down_once_there_is_some)
{
    TrackerBench watch;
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
    TrackerBench watch;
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
    TrackerBench watch;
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
    TrackerBench watch;
    const NoMemory none;
    watch.tracker.app_opened("NFC", probe());
    watch.fail(4096);
    watch.run_for(3000);
    watch.tracker.app_closed();
    watch.run_for(3000);
    EXPECT_FALSE(none.would_restart());
}

TEST(tracker_takes_no_more_room_for_a_burst_of_failures_than_it_asks_for)
{
    constexpr size_t kRoom = 12 * 1024;
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    static const std::string function(250, 'f');         /* every line as long as a line can be */
    TrackerBench watch;
    const auto burst = [&] {
        for (size_t i = 0; i < 16; i++) watch.tracker.failures().record(SIZE_MAX, 0x804, function.c_str(), "wifi", 0);
    };
    burst();
    watch.run_for(1100);                                 /* the list of the last failures has its size now */
    watch.tracker.keep_failures_in(current.substr(0, current.size() - 4));
    watch.heard.lines.clear();
    watch.heard.lines.reserve(16);
    test_platform_set_room(HeapToAsk::kAny, kRoom - 1);
    burst();
    watch.run_for(60000);
    EXPECT_TRUE(watch.heard.lines.empty());
    test_platform_set_room(HeapToAsk::kAny, kRoom);
    const PeakMemory peak;
    watch.run_for(1100);
    const size_t held = peak.so_far();
    EXPECT_EQ(watch.heard.lines.size(), 16u);
    const std::string written = contents_of(current);
    EXPECT_EQ(std::count(written.begin(), written.end(), '\n'), 16);
    size_t kept_by_the_test = 0;
    for (const std::string &line : watch.heard.lines) kept_by_the_test += line.capacity() + 1;
    EXPECT_TRUE(held - kept_by_the_test <= kRoom);
    test_platform_set_room(HeapToAsk::kAny, SIZE_MAX);
}

TEST(tracker_repeats_a_low_memory_notice_that_found_no_memory_until_it_was_given)
{
    TrackerBench watch;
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
    TrackerBench watch;
    s_ram.largest = 12000;
    watch.heard.busy = true;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.asked, 5);                     /* every 2 s, not every loop */
    watch.heard.busy = false;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    EXPECT_EQ(watch.heard.asked, 6);
}

TEST(tracker_repeats_a_low_memory_notice_that_ran_out_of_memory)
{
    TrackerBench watch;
    s_ram.largest = 12000;
    watch.heard.out_of_memory = true;                    /* another task took what there was a moment ago */
    watch.run_for(3000);
    EXPECT_EQ(watch.heard.asked, 2);
    watch.heard.out_of_memory = false;
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
}

TEST(tracker_drops_a_low_memory_notice_that_is_no_longer_true)
{
    TrackerBench watch;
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
    TrackerBench watch;
    s_ram.largest = 12000;
    test_platform_set_room(HeapToAsk::kPsram, kRoomToTell - 1);      /* strings would still fit elsewhere */
    watch.run_for(10000);
    EXPECT_TRUE(watch.heard.low.empty());
    test_platform_set_room(HeapToAsk::kPsram, kRoomToTell);
    watch.run_for(10000);
    EXPECT_EQ(watch.heard.low.size(), 1u);
    test_platform_set_room(HeapToAsk::kPsram, SIZE_MAX);
}

#endif /* LIFECYCLE_HOST_TEST */
