/**
 * @file  tracker_bench.h
 * @brief For the tests of MemoryTracker: a tracker on a clock and a heap the test sets, and who listens to it.
 */
#pragma once

#include "core/memory/memory_tracker.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <new>
#include <string>
#include <vector>

constexpr size_t kRoomToTell = 5000;
inline internal_ram_t s_ram;
inline std::function<void()> s_at_look;          /* what another task does while the tracker looks at the RAM */

inline internal_ram_t probe()
{
    if (s_at_look) s_at_look();
    return s_ram;
}

struct Heard final : MemoryListener {
    std::vector<std::string> lines;
    std::vector<size_t> low;
    bool busy = false;                           /* something else covers the screen */
    bool out_of_memory = false;
    std::function<void()> at_line;               /* what happens while the log takes a line */
    int asked = 0;
    void allocation_failed(const char *line) override
    {
        if (at_line) at_line();
        if (out_of_memory) throw std::bad_alloc();
        lines.push_back(line);
    }
    bool memory_low(internal_ram_t now) override
    {
        asked++;
        if (out_of_memory) throw std::bad_alloc();
        if (busy) return false;
        const std::string text(100, 'x');        /* as a real notice, which is made of strings */
        low.push_back(now.largest);
        return true;
    }
};

struct TrackerBench {
    Heard heard;
    MemoryTracker tracker{probe, heard, { 1000, 20000, 4000, kRoomToTell }};
    uint32_t now_ms = 0;

    TrackerBench() { s_ram = { 50000, 30000 }; }
    ~TrackerBench() { s_at_look = nullptr; }
    void run_for(uint32_t ms)
    {
        for (const uint32_t end = now_ms + ms; now_ms < end; now_ms += 50) tracker.poll(now_ms);
    }
    void fail(size_t size) { tracker.failures().record(size, 0x804, "heap_caps_malloc", "wifi", now_ms); }
};

/* The sizes of the failures in a log, one line each. A line that is none counts as 0. */
inline std::vector<size_t> sizes_in(const std::string &log)
{
    std::vector<size_t> sizes;
    for (size_t at = 0, end; at < log.size(); at = end + 1) {
        end = std::min(log.find('\n', at), log.size());
        size_t size = 0;
        sscanf(log.substr(at, end - at).c_str(), "alloc failed: %zu bytes", &size);
        sizes.push_back(size);
    }
    return sizes;
}
