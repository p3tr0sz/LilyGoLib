#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_tracker_shortage_test.cpp
 * @brief Host tests for MemoryTracker when there is no memory, or too little, for its own work.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "temporary_folder.h"
#include "tools/lifecycle_test_platform.h"
#include "tracker_bench.h"

#include <algorithm>

TEST(tracker_still_has_a_failure_that_ran_out_of_memory_on_its_way_to_the_log)
{
    Watch watch;
    watch.heard.out_of_memory = true;                    /* another task took what there was a moment ago */
    watch.fail(4096);
    watch.run_for(1100);
    watch.heard.out_of_memory = false;
    watch.fail(64);
    watch.run_for(1100);
    EXPECT_EQ(watch.heard.lines.size(), 1u);
    const MemorySnapshot memory = watch.tracker.snapshot();
    EXPECT_EQ(memory.failures.size(), 2u);
    EXPECT_EQ(memory.failures[0].allocation.size, 4096u);
    EXPECT_EQ(memory.dropped, 0u);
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

TEST(tracker_repeats_a_low_memory_notice_that_ran_out_of_memory)
{
    Watch watch;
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
