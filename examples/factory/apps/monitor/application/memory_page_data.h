/**
 * @file  memory_page_data.h
 * @brief Everything the memory page shows, small enough to be held while it is open.
 */
#pragma once

#include "core/memory/memory_snapshot.h"
#include "memory_graph.h"

#include <cstddef>
#include <cstdint>
#include <vector>

/* What building the page takes of LVGL's memory at most, with a row for each of 16 failures and 64 apps: measured
 * in the simulator, see tests/memory_page_test.mjs. */
constexpr size_t kMemoryPageRoom = 160 * 1024;

struct MemoryPageData {
    uint32_t uptime_s = 0;
    internal_ram_t now = {};
    MemoryGraph graph;
    std::vector<MemoryFailure> failures;       /* newest first */
    uint32_t dropped = 0;
    std::vector<AppRamRow> apps;               /* worst first */
};

/* The snapshot as the page shows it. Allocates nothing: the lists are taken over. */
MemoryPageData memory_page_data(MemorySnapshot &&memory);

/* UI thread. The full history is copied, reduced and freed again before this returns. false: there is no room now for
 * the copy or for the page, and `out` is as it was. */
bool read_memory_page(MemoryPageData &out);
