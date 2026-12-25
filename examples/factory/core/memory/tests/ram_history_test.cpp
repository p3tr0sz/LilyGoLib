#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  ram_history_test.cpp
 * @brief Host tests for RamHistory: empty, full, wrapped, and no memory. When to sample is MemoryTracker's.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/ram_history.h"

TEST(history_starts_empty_and_lists_oldest_first)
{
    RamHistory history;
    EXPECT_EQ(history.size(), 0u);
    history.add({ 100, 50 });
    history.add({ 90, 40 });
    EXPECT_EQ(history.size(), 2u);
    EXPECT_EQ(history.at(0).free, 100u);
    EXPECT_EQ(history.at(1).free, 90u);
    EXPECT_EQ(history.at(1).largest, 40u);
}

TEST(history_keeps_the_last_day_only)
{
    RamHistory history;
    for (size_t i = 0; i < RamHistory::kSamples + 3; i++) history.add({ i, i });
    EXPECT_EQ(history.size(), RamHistory::kSamples);
    EXPECT_EQ(history.at(0).free, 3u);
    EXPECT_EQ(history.at(RamHistory::kSamples - 1).free, RamHistory::kSamples + 2);
}

TEST(history_filled_exactly_still_has_its_first_sample)
{
    RamHistory history;
    for (size_t i = 0; i < RamHistory::kSamples; i++) history.add({ i, i });
    EXPECT_EQ(history.size(), RamHistory::kSamples);
    EXPECT_EQ(history.at(0).free, 0u);
    EXPECT_EQ(history.at(RamHistory::kSamples - 1).free, RamHistory::kSamples - 1);
}

TEST(history_without_memory_keeps_nothing_and_starts_when_there_is_some)
{
    RamHistory history;
    {
        const NoMemory none;
        history.add({ 1, 1 });
        EXPECT_FALSE(none.would_restart());
    }
    EXPECT_EQ(history.size(), 0u);
    history.add({ 2, 2 });
    EXPECT_EQ(history.size(), 1u);
    EXPECT_EQ(history.at(0).free, 2u);
}

#endif /* LIFECYCLE_HOST_TEST */
