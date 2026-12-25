#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  failure_log_opener_test.cpp
 * @brief Host tests for FailureLogOpener: flash that is not there yet, no memory, and how often it asks.
 */
#include "tools/host_test.h"

#include "core/memory/tests/allocation_control.h"
#include "core/memory/tests/temporary_folder.h"
#include "memory_fakes.h"
#include "services/memory/failure_log_opener.h"

static constexpr uint32_t kRetryMs = FailureLogOpener::kRetryMs;

namespace {

struct Silent final : MemoryListener {
    void allocation_failed(const char *) override {}
    bool memory_low(internal_ram_t) override { return true; }
};

/* A tracker, a flash volume that a test mounts, and a way to see whether failures reach it. */
struct Bench {
    TemporaryFolder flash;
    const std::string file = flash.file("log/memory-failures.log");
    const std::string folder = flash.file("log");
    const std::string root = folder.substr(0, folder.size() - 4);
    Silent listener;
    MemoryTracker tracker{[] { return internal_ram_t{ 50000, 30000 }; }, listener, { 1000, 20000, 4000, 0 }};
    FailureLogOpener opener;
    uint32_t tracker_ms = 0;

    Bench() { memory_fakes_set_flash_root(nullptr); }
    ~Bench() { memory_fakes_set_flash_root(nullptr); }
    void mount() { memory_fakes_set_flash_root(root.c_str()); }
    bool failures_reach_flash()
    {
        tracker.failures().record(4096, 0x804, "malloc", "t", 0);
        tracker.poll(tracker_ms += 1000);
        return !contents_of(file).empty();
    }
};

}  // namespace

TEST(failure_log_opens_at_once_when_flash_is_there)
{
    Bench b;
    b.mount();
    b.opener.poll(b.tracker, 0);
    EXPECT_TRUE(b.failures_reach_flash());
}

TEST(failure_log_opens_in_a_folder_that_exists_already)
{
    Bench b;
    b.mount();
    mkdir(b.folder.c_str(), 0775);
    b.opener.poll(b.tracker, 0);
    EXPECT_TRUE(b.failures_reach_flash());
}

TEST(failure_log_opens_later_when_flash_was_not_mounted_at_first)
{
    Bench b;
    b.opener.poll(b.tracker, 0);
    b.mount();
    b.opener.poll(b.tracker, kRetryMs - 1);
    EXPECT_FALSE(b.failures_reach_flash());
    b.opener.poll(b.tracker, kRetryMs);
    EXPECT_TRUE(b.failures_reach_flash());
}

TEST(failure_log_opens_later_when_memory_was_refused_at_first)
{
    Bench b;
    b.mount();
    {
        const NoMemory none;
        b.opener.poll(b.tracker, 0);
        EXPECT_FALSE(none.would_restart());
    }
    EXPECT_FALSE(b.failures_reach_flash());
    b.opener.poll(b.tracker, kRetryMs);
    EXPECT_TRUE(b.failures_reach_flash());
}

TEST(failure_log_opens_later_when_its_folder_could_not_be_made)
{
    Bench b;
    memory_fakes_set_flash_root("/no/such/volume");
    b.opener.poll(b.tracker, 0);
    b.mount();
    b.opener.poll(b.tracker, kRetryMs);
    EXPECT_TRUE(b.failures_reach_flash());
}

TEST(failure_log_asks_for_flash_only_now_and_then_and_never_again_once_open)
{
    Bench b;
    const int before = memory_fakes_flash_asked();
    for (uint32_t ms = 0; ms < 2 * kRetryMs; ms += 5) b.opener.poll(b.tracker, ms);
    EXPECT_EQ(memory_fakes_flash_asked() - before, 2);
    b.mount();
    for (uint32_t ms = 2 * kRetryMs; ms < 5 * kRetryMs; ms += 5) b.opener.poll(b.tracker, ms);
    EXPECT_EQ(memory_fakes_flash_asked() - before, 3);
}

#endif /* LIFECYCLE_HOST_TEST */
