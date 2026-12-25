/**
 * @file  memory_graph.h
 * @brief The history of internal RAM as the few columns a small graph can show.
 *
 * Each column keeps the lowest figures of its time, because the low points are what matters: a minute without
 * room for Bluetooth must not disappear in an average. The time axis is as short as the history allows.
 */
#pragma once

#include "core/memory/ram_history.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct GraphColumn {
    static constexpr uint16_t kNothing = UINT16_MAX;

    uint16_t free_kb = kNothing;
    uint16_t largest_kb = kNothing;

    /* The watch slept or was off for all of it. */
    bool is_gap() const { return free_kb == kNothing; }
    bool operator==(const GraphColumn &other) const
    {
        return free_kb == other.free_kb && largest_kb == other.largest_kb;
    }
};

struct MemoryGraph {
    static constexpr size_t kColumns = 120;

    uint32_t hours = 0;                /* from the left edge to now */
    uint16_t top_kb = 0;               /* the value of the upper edge; the lower one is 0 */
    GraphColumn lowest;                /* of the time shown, each figure by itself; a gap when there is nothing */
    std::array<GraphColumn, kColumns> columns;         /* oldest first */

    bool operator==(const MemoryGraph &other) const
    {
        return hours == other.hours && top_kb == other.top_kb && columns == other.columns;
    }
};

/* `history` is oldest first, `now` a reading of this moment: the last sample can be a minute old, and the graph must
 * not end at other figures than those shown beside it. Without a history there is no graph. Allocates nothing. */
MemoryGraph memory_graph(const std::vector<RamSample> &history, const RamSample &now);
