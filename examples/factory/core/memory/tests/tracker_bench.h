/**
 * @file  tracker_bench.h
 * @brief For the tests of MemoryTracker: a tracker on a clock and a heap the test sets, and who listens to it.
 */
#pragma once

#include "core/memory/memory_tracker.h"

#include <new>
#include <string>
#include <vector>

constexpr size_t kRoomToTell = 5000;
inline internal_ram_t s_ram;
inline FailureRing *s_failing = nullptr;         /* set: an allocation fails on another task at every look */

inline internal_ram_t probe()
{
    if (s_failing) s_failing->record(1, 0x804, "malloc", "wifi", 0);
    return s_ram;
}

struct Heard final : MemoryListener {
    std::vector<std::string> lines;
    std::vector<size_t> low;
    bool busy = false;                           /* something else covers the screen */
    bool out_of_memory = false;
    FailureRing *failing = nullptr;              /* set: writing a line down fails to allocate, too */
    int asked = 0;
    void allocation_failed(const char *line) override
    {
        if (failing) failing->record(2, 0x804, "malloc", "loopTask", 0);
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

struct Watch {
    Heard heard;
    MemoryTracker tracker{probe, heard, { 1000, 20000, 4000, kRoomToTell }};
    uint32_t now_ms = 0;

    Watch() { s_ram = { 50000, 30000 }; }
    void run_for(uint32_t ms)
    {
        for (const uint32_t end = now_ms + ms; now_ms < end; now_ms += 50) tracker.poll(now_ms);
    }
    void fail(size_t size) { tracker.failures().record(size, 0x804, "heap_caps_malloc", "wifi", now_ms); }
};
