#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_graph_test.cpp
 * @brief Host tests for the reduction of a whole history to a few columns; small ones are in
 *        memory_page_cases.tsv.
 */
#include "tools/host_test.h"

#include "apps/monitor/application/memory_graph.h"
#include "core/memory/tests/allocation_control.h"

#include <algorithm>

static std::vector<RamSample> full_day(uint32_t from_s)
{
    std::vector<RamSample> day;
    for (uint32_t i = 0; i < RamHistory::kSamples; i++) day.push_back({ from_s + 60 * i, 90 * 1024, 70 * 1024 });
    return day;
}

static size_t gaps(const MemoryGraph &graph)
{
    return (size_t)std::count_if(graph.columns.begin(), graph.columns.end(),
                                 [](const GraphColumn &column) { return column.is_gap(); });
}

/* The history, and the same figures still now. */
static MemoryGraph graph_at(const std::vector<RamSample> &history, uint32_t now_s)
{
    return memory_graph(history, { now_s, history.back().free, history.back().largest });
}

TEST(graph_of_a_full_day_has_no_gap)
{
    const std::vector<RamSample> day = full_day(0);
    const MemoryGraph graph = graph_at(day, day.back().at_s + 59);
    EXPECT_EQ(graph.hours, 24u);
    EXPECT_EQ(gaps(graph), 0u);
    EXPECT_EQ(graph.columns.front(), (GraphColumn{ 90, 70 }));
    EXPECT_EQ(graph.columns.back(), (GraphColumn{ 90, 70 }));
}

/* Wherever it is: in the middle of a column, or in the first or last minute shown. */
TEST(graph_keeps_one_low_minute_of_a_full_day)
{
    for (const size_t minute : { 0u, 1u, 700u, 1438u, 1439u }) {
        std::vector<RamSample> day = full_day(0);
        day[minute] = { day[minute].at_s, 30 * 1024, 5 * 1024 };
        const MemoryGraph graph = graph_at(day, day.back().at_s);
        const auto low = std::count(graph.columns.begin(), graph.columns.end(), GraphColumn{ 30, 5 });
        EXPECT_TRUE(low == 1);
        EXPECT_EQ(graph.lowest, (GraphColumn{ 30, 5 }));
    }
}

/* Lows of free and of the largest block at different times both stay. */
TEST(graph_takes_the_lowest_of_each_figure_by_itself)
{
    const MemoryGraph graph = graph_at({ { 0, 40 * 1024, 30 * 1024 }, { 60, 50 * 1024, 10 * 1024 } }, 86400 - 1);
    EXPECT_EQ(graph.lowest, (GraphColumn{ 40, 10 }));
}

TEST(graph_shows_only_the_last_24_hours_of_a_history_with_nights)
{
    std::vector<RamSample> history = full_day(0);
    for (size_t i = 720; i < history.size(); i++) history[i].at_s += 36 * 3600;      /* slept for 36 hours */
    history[5].free = 1024;                                                          /* before that */
    const MemoryGraph graph = graph_at(history, history.back().at_s);
    EXPECT_EQ(graph.hours, 24u);
    EXPECT_EQ(graph.lowest.free_kb, 90u);
    EXPECT_TRUE(gaps(graph) >= 59 && gaps(graph) <= 60);
}

/* The clock of the history ends after 136 years; nothing may wrap on the way. */
TEST(graph_at_the_end_of_the_clock)
{
    const MemoryGraph graph = graph_at({ { UINT32_MAX - 60, 1024, 1024 }, { UINT32_MAX - 1, 2048, 1024 } },
                                       UINT32_MAX - 1);
    EXPECT_EQ(graph.hours, 1u);
    EXPECT_EQ(graph.columns.back(), (GraphColumn{ 1, 1 }));        /* the first one holds until the second */
    EXPECT_EQ(gaps(graph), 117u);
}

TEST(graph_with_more_memory_than_a_column_holds_is_no_gap)
{
    const MemoryGraph graph = graph_at({ { 0, UINT32_MAX, UINT32_MAX } }, 0);
    EXPECT_FALSE(graph.columns.back().is_gap());
    EXPECT_TRUE(graph.top_kb >= graph.columns.back().free_kb);
}

/* An app opened after the last sample: the figures beside the graph know that already. */
TEST(graph_of_a_full_day_ends_at_the_reading_of_now)
{
    const std::vector<RamSample> day = full_day(0);
    const MemoryGraph graph = memory_graph(day, { day.back().at_s + 50, 57 * 1024, 45 * 1024 });
    EXPECT_EQ(graph.columns.back(), (GraphColumn{ 57, 45 }));
    EXPECT_EQ(graph.columns[MemoryGraph::kColumns - 2], (GraphColumn{ 90, 70 }));
    EXPECT_EQ(graph.lowest, (GraphColumn{ 57, 45 }));
}

TEST(graph_takes_no_memory)
{
    const std::vector<RamSample> day = full_day(0);
    const AllocationCount count;
    const MemoryGraph graph = graph_at(day, day.back().at_s);
    EXPECT_EQ(count.so_far(), 0u);
    EXPECT_TRUE(sizeof(graph) < 600);                      /* the open page holds one, in internal RAM */
}

TEST(graph_is_the_same_until_something_in_it_changes)
{
    const std::vector<RamSample> history = { { 0, 90 * 1024, 70 * 1024 } };
    const MemoryGraph graph = graph_at(history, 5);
    EXPECT_TRUE(graph == graph_at(history, 25));       /* or an open page repaints it all the time */
    EXPECT_FALSE(graph == graph_at(history, 35));
    EXPECT_FALSE(graph == graph_at({ { 0, 90 * 1024, 69 * 1024 } }, 5));
}

#endif /* LIFECYCLE_HOST_TEST */
