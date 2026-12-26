/**
 * @file  memory_page_data.cpp
 * @brief Everything the memory page shows (memory_page_data.h).
 */
#include "memory_page_data.h"

#include "core/memory/memory_room.h"
#include "current_memory.h"
#include "worst_first.h"

#include <algorithm>
#include <utility>

MemoryPageData memory_page_data(MemorySnapshot &&memory)
{
    MemoryPageData data;
    data.uptime_s = memory.uptime_s;
    data.now = memory.now;
    data.graph = memory_graph(memory.history,
                              { memory.uptime_s, (uint32_t)memory.now.free, (uint32_t)memory.now.largest });
    data.failures = std::move(memory.failures);
    std::reverse(data.failures.begin(), data.failures.end());
    data.dropped = memory.dropped;
    data.apps = std::move(memory.apps);
    sort_worst_first(data.apps);
    return data;
}

bool read_memory_page(MemoryPageData &out)
{
    if (!memory_has_room_for(HeapToAsk::kPsram, kMemoryPageRoom)) return false;
    MemorySnapshot memory;
    if (!current_memory(memory)) return false;
    out = memory_page_data(std::move(memory));
    return true;
}

bool has_room_for_a_message()
{
    return memory_has_room_for(HeapToAsk::kPsram, kMessageRoom);
}
