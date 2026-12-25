/**
 * @file  memory_graph.cpp
 * @brief The history of internal RAM as columns (memory_graph.h). The desktop does the same in
 *        web/apps/monitor/memory_graph.js; tests/memory_page_cases.tsv holds both to it.
 */
#include "memory_graph.h"

#include <algorithm>

/* Each a whole number of seconds per column. */
static constexpr uint32_t kHours[] = { 1, 3, 6, 12, 24 };
static constexpr uint32_t kLongest = 24;
static constexpr uint16_t kTops[] = { 32, 64, 96, 128, 192, 256, 384, 512 };
/* Samples come once a minute, a little late when the watch is busy. Further apart than this, it slept. */
static constexpr uint32_t kGapSeconds = 2 * RamHistory::kSampleEverySeconds;

static uint32_t column_seconds(uint32_t hours)
{
    return hours * 3600 / MemoryGraph::kColumns;
}

/* The column at the left edge, counted from the start of the watch: before it in the first hours. */
static int64_t first_column(uint32_t hours, uint32_t uptime_s)
{
    return (int64_t)(uptime_s / column_seconds(hours)) + 1 - (int64_t)MemoryGraph::kColumns;
}

static bool is_shown(uint32_t at_s, uint32_t hours, uint32_t uptime_s)
{
    return (int64_t)(at_s / column_seconds(hours)) >= first_column(hours, uptime_s);
}

static uint32_t hours_for(const std::vector<RamSample> &history, uint32_t uptime_s)
{
    if (history.empty()) return kHours[0];
    for (const uint32_t hours : kHours) {
        if (is_shown(history.front().at_s, hours, uptime_s)) return hours;
    }
    return kLongest;
}

static uint16_t top_for(uint32_t highest_kb)
{
    for (const uint16_t top : kTops) {
        if (highest_kb <= top) return top;
    }
    return (uint16_t)std::min<uint32_t>((highest_kb + 255) / 256 * 256, UINT16_MAX);
}

/* A figure is never taken for a gap. */
static uint16_t kilobytes(uint32_t bytes)
{
    return (uint16_t)std::min<uint32_t>(bytes / 1024, GraphColumn::kNothing - 1);
}

static void lower(GraphColumn &column, const RamSample &sample)
{
    column.free_kb = std::min(column.free_kb, kilobytes(sample.free));
    column.largest_kb = std::min(column.largest_kb, kilobytes(sample.largest));
}

/* A sample holds until the next one, or for its own minute when the watch slept after it. */
static uint32_t end_of(const std::vector<RamSample> &history, size_t i, uint32_t uptime_s)
{
    const uint32_t at_s = history[i].at_s;
    const uint32_t next_s = i + 1 < history.size() ? history[i + 1].at_s : uptime_s + 1;
    return next_s - at_s <= kGapSeconds ? next_s : at_s + RamHistory::kSampleEverySeconds;
}

MemoryGraph memory_graph(const std::vector<RamSample> &history, uint32_t uptime_s)
{
    MemoryGraph graph;
    graph.hours = hours_for(history, uptime_s);
    const int64_t first = first_column(graph.hours, uptime_s);
    const uint32_t seconds = column_seconds(graph.hours);
    uint16_t highest_kb = 0;
    for (size_t i = 0; i < history.size(); i++) {
        const uint32_t end_s = std::max(end_of(history, i, uptime_s), history[i].at_s + 1);
        const int64_t from = std::max<int64_t>((int64_t)(history[i].at_s / seconds) - first, 0);
        const int64_t to = std::min<int64_t>((int64_t)((end_s - 1) / seconds) - first, MemoryGraph::kColumns - 1);
        for (int64_t column = from; column <= to; column++) lower(graph.columns[(size_t)column], history[i]);
        if (from > to) continue;
        lower(graph.lowest, history[i]);
        highest_kb = std::max(highest_kb, kilobytes(history[i].free));
    }
    graph.top_kb = top_for(highest_kb);
    return graph;
}
