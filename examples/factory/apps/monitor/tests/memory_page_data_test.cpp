#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_page_data_test.cpp
 * @brief Host tests for what the memory page holds, and that it is not read at all when there is no room.
 */
#include "tools/host_test.h"

#include "apps/monitor/application/memory_page_data.h"
#include "core/memory/tests/allocation_control.h"
#include "core/lifecycle/tests/fake_platform.h"

#include <string>

static AppRamRow app(const char *name, uint32_t counted, int32_t worst_free)
{
    AppRamRow row = {};
    snprintf(row.app, sizeof(row.app), "%s", name);
    row.counted = counted;
    row.worst_free = worst_free;
    return row;
}

/* As full as it gets: 16 failures, 64 apps and a whole day. */
static MemorySnapshot full_snapshot()
{
    MemorySnapshot memory;
    memory.now = { 50000, 30000 };
    memory.dropped = 3;
    for (uint32_t i = 0; i < 16; i++) memory.failures.push_back({ { i, 0, "malloc", "loop", i }, "NFC", { 0, 0 } });
    for (int32_t i = 0; i < 64; i++) memory.apps.push_back(app(std::to_string(i).c_str(), i % 2, i % 2 ? -i : 0));
    for (uint32_t i = 0; i < RamHistory::kSamples; i++) memory.history.push_back({ i * 60, 50000, 30000 });
    memory.uptime_s = memory.history.back().at_s;
    return memory;
}

TEST(page_data_of_a_watch_that_just_started)
{
    const MemoryPageData data = memory_page_data({});
    EXPECT_TRUE(data.failures.empty() && data.apps.empty() && data.dropped == 0);
    EXPECT_TRUE(data.graph.lowest.is_gap());
}

TEST(page_data_has_the_newest_failure_and_the_worst_app_first)
{
    const MemoryPageData data = memory_page_data(full_snapshot());
    EXPECT_EQ(data.failures.size(), 16u);
    EXPECT_EQ(data.failures.front().allocation.size, 15u);
    EXPECT_EQ(data.failures.back().allocation.size, 0u);
    EXPECT_EQ(data.apps.size(), 64u);
    EXPECT_STREQ(data.apps.front().app, "63");
    EXPECT_STREQ(data.apps.back().app, "8");                /* never counted: after all others, by name */
    EXPECT_EQ(data.dropped, 3u);
    EXPECT_EQ(data.now.free, 50000u);
    EXPECT_EQ(data.uptime_s, 1439u * 60);
    EXPECT_EQ(data.graph.hours, 24u);
}

TEST(page_data_has_a_graph_that_ends_at_the_numbers_above_it)
{
    MemorySnapshot memory = full_snapshot();
    memory.now = { 30 * 1024, 9 * 1024 };
    EXPECT_EQ(memory_page_data(std::move(memory)).graph.columns.back(), (GraphColumn{ 30, 9 }));
}

TEST(page_data_takes_no_memory_and_leaves_the_history_behind)
{
    MemorySnapshot memory = full_snapshot();
    const AllocationCount count;
    const MemoryPageData data = memory_page_data(std::move(memory));
    EXPECT_EQ(count.so_far(), 0u);
    EXPECT_TRUE(sizeof(data) < 700);
}

TEST(page_data_is_read_from_this_watch)
{
    test_platform_set_ram(12345, 6789);
    MemoryPageData data;
    EXPECT_TRUE(read_memory_page(data));
    EXPECT_EQ(data.now.free, 12345u);
    EXPECT_EQ(data.now.largest, 6789u);
    test_platform_set_ram(40 * 1024, 20 * 1024);
}

static void expect_untouched(const MemoryPageData &data)
{
    EXPECT_EQ(data.dropped, 77u);
    EXPECT_TRUE(data.failures.empty() && data.apps.empty() && data.graph.hours == 0);
}

TEST(page_data_is_refused_without_room_for_the_page)
{
    MemoryPageData data;
    data.dropped = 77;
    test_platform_set_room(HeapToAsk::kPsram, kMemoryPageRoom - 1);
    EXPECT_FALSE(read_memory_page(data));
    expect_untouched(data);
    test_platform_set_room(HeapToAsk::kPsram, kMemoryPageRoom);
    EXPECT_TRUE(read_memory_page(data));
    test_platform_set_room(HeapToAsk::kPsram, SIZE_MAX);
}

TEST(message_is_shown_only_with_room_for_it)
{
    test_platform_set_room(HeapToAsk::kPsram, kMessageRoom - 1);
    EXPECT_FALSE(has_room_for_a_message());
    test_platform_set_room(HeapToAsk::kPsram, kMessageRoom);
    EXPECT_TRUE(has_room_for_a_message());
    test_platform_set_room(HeapToAsk::kPsram, SIZE_MAX);
}

TEST(page_data_is_refused_without_room_for_the_copy)
{
    MemoryPageData data;
    data.dropped = 77;
    test_platform_set_room(HeapToAsk::kAny, 1024);
    EXPECT_FALSE(read_memory_page(data));
    expect_untouched(data);
    test_platform_set_room(HeapToAsk::kAny, SIZE_MAX);
}

TEST(page_data_is_refused_with_no_memory_at_all_and_nothing_throws)
{
    MemoryPageData data;
    const NoMemory none;
    EXPECT_FALSE(read_memory_page(data));
    EXPECT_FALSE(none.would_restart());
}

#endif /* LIFECYCLE_HOST_TEST */
