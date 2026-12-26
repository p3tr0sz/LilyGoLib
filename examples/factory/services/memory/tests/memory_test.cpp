#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_test.cpp
 * @brief Host tests for the memory tracking service: the one tracker, wired to callbacks and flash. There is only
 *        one per program, so these are one story told in order.
 */
#include "tools/host_test.h"

#include "core/memory/bluetooth_need.h"
#include "core/memory/tests/allocation_control.h"
#include "core/memory/tests/temporary_folder.h"
#include "memory_fakes.h"
#include "services/memory/memory.h"
#include "core/lifecycle/tests/fake_platform.h"

static std::string s_logged, s_warned;
static bool s_message_open = false;
static uint32_t s_now_ms = 0;

static void run_for(uint32_t ms)
{
    for (const uint32_t end = s_now_ms + ms; s_now_ms < end; s_now_ms += 100) memory_tracking::poll(s_now_ms);
}

TEST(service_writes_failures_of_start_up_to_flash_and_the_log)
{
    TemporaryFolder folder;
    const std::string file = folder.file("log/memory-failures.log"), log_folder = folder.file("log");
    const std::string root = log_folder.substr(0, log_folder.size() - 4);
    test_platform_set_ram(50000, 30000);
    memory_tracking::begin({ [](const char *line) { s_logged += line; },
                             [](const char *title, const char *text) {
                                 if (s_message_open) return false;
                                 s_warned += std::string(title) + "|" + text;
                                 return true;
                             } });
    memory_fakes_ring()->record(4096, 0x804, "malloc", "setup", 5);       /* flash is not mounted yet */
    memory_fakes_set_flash_root(root.c_str());
    run_for(100);
    EXPECT_TRUE(s_logged.find("alloc failed: 4096 bytes") == 0);
    EXPECT_TRUE(contents_of(file) == s_logged + "\n");
    remove(file.c_str());
}

TEST(service_does_not_warn_while_bluetooth_can_still_start)
{
    test_platform_set_ram(50000, kBluetoothLargestBlock);
    run_for(5000);
    EXPECT_TRUE(s_warned.empty());
}

TEST(service_warns_in_words_when_the_largest_block_is_too_small)
{
    test_platform_set_ram(50000, 12 * 1024);
    s_message_open = true;
    run_for(5000);
    EXPECT_TRUE(s_warned.empty());
    s_message_open = false;
    run_for(5000);
    EXPECT_STREQ(s_warned.c_str(), "Memory is low|Bluetooth may not start: 12 KB in one piece, it needs 20 KB. "
                                   "Restarting the watch frees memory.");
    test_platform_set_ram(50000, 30000);
}

TEST(service_counts_an_app_once_memory_is_at_rest)
{
    run_for(20000);
    EXPECT_TRUE(memory_tracking::at_rest());
    memory_tracking::app_observer().app_opened("NFC", { 50000, 30000 });
    memory_tracking::app_observer().app_closed();
    test_platform_set_ram(48976, 30000);
    run_for(14000);
    EXPECT_FALSE(memory_tracking::at_rest());
    EXPECT_EQ(memory_tracking::app_row("NFC").opens, 1u);
    run_for(2000);
    MemorySnapshot memory;
    EXPECT_TRUE(memory_tracking::snapshot(memory));
    EXPECT_EQ(memory.apps.size(), 1u);
    EXPECT_EQ(memory.apps[0].last_free, -1024);
}

TEST(service_says_when_there_is_no_memory_for_a_snapshot)
{
    MemorySnapshot memory;
    const NoMemory none;
    EXPECT_FALSE(memory_tracking::snapshot(memory));
    EXPECT_FALSE(none.would_restart());
}

TEST(service_takes_missing_callbacks)
{
    memory_tracking::begin({ nullptr, nullptr });
    memory_fakes_ring()->record(1, 0, "malloc", "t", 0);
    test_platform_set_ram(50000, 100);
    run_for(5000);
    MemorySnapshot memory;
    EXPECT_TRUE(memory_tracking::snapshot(memory));
    EXPECT_EQ(memory.failures.size(), 2u);
    test_platform_set_ram(40 * 1024, 20 * 1024);
}

TEST(service_takes_no_more_room_for_a_full_snapshot_than_it_asks_for)
{
    for (int i = 0; i < 64; i++) {
        memory_tracking::app_observer().app_opened(std::to_string(i).c_str(), { 50000, 30000 });
        memory_fakes_ring()->record(4096, 0x804, "malloc", "t", 5);
        memory_tracking::app_observer().app_closed();
    }
    for (int minute = 0; minute < 24 * 60; minute++) memory_tracking::poll(s_now_ms += 60000);
    run_for(20000);
    const PeakMemory peak;
    MemorySnapshot memory;
    EXPECT_TRUE(memory_tracking::snapshot(memory));
    EXPECT_TRUE(memory.history.size() == RamHistory::kSamples && memory.failures.size() == 16);
    EXPECT_EQ(peak.so_far(), 32u * 1024);                /* the trial itself, and nothing above it */
}

#endif /* LIFECYCLE_HOST_TEST */
