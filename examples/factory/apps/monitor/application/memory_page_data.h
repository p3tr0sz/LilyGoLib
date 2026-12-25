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

/* More than the page takes of LVGL's memory with a row for each of 16 failures and 64 apps. tests/memory_page_test.mjs
 * measures it in the simulator, whose pointers are twice as long: 168 KB, so the watch needs less. */
constexpr size_t kMemoryPageRoom = 192 * 1024;

/* More than a short message at the bottom of the screen takes. */
constexpr size_t kMessageRoom = 8 * 1024;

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

/* Asked before saying that there was no room for the page: LVGL ends the firmware when it finds none. */
bool has_room_for_a_message();
