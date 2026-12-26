/**
 * @file  memory_sim.cpp
 * @brief The simulator's internal RAM: a typical watch's figure (the desktop has no such limit) until a test
 *        sets another, and allocations that fail on request.
 */
#ifndef ARDUINO

#include "../memory.h"
#include "../memory_platform.h"
#include "core/memory/memory_room.h"
#include "sim_ram.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>

static std::atomic<size_t> s_free{40 * 1024};
static std::atomic<size_t> s_largest{20 * 1024};
static SimPsram s_psram{4 * 1024 * 1024, 4 * 1024 * 1024};
static const auto s_started = std::chrono::steady_clock::now();
static FailureRing *s_ring = nullptr;

internal_ram_t internal_ram_now(void)
{
    return { s_free, std::min<size_t>(s_free, s_largest) };
}

bool sim_ram_take(size_t bytes)
{
    if (bytes > internal_ram_now().largest) return false;
    s_free -= bytes;
    return true;
}

void sim_ram_give_back(size_t bytes)
{
    s_free += bytes;
}

SimPsram &sim_psram()
{
    return s_psram;
}

void *memory_trial_block(HeapToAsk heap, size_t bytes)
{
    if (heap == HeapToAsk::kPsram && !s_psram.has_room(bytes)) return nullptr;
    return malloc(bytes);
}

void memory_platform_watch_failures(FailureRing &ring)
{
    s_ring = &ring;
}

namespace memory_tracking {

void sim_set_ram(internal_ram_t ram)
{
    s_free = ram.free;
    s_largest = ram.largest;
}

void sim_set_psram(uint32_t free, uint32_t largest)
{
    s_psram.set(free, largest);
}

void sim_fail_allocation(size_t size, uint32_t caps)
{
    const auto uptime = std::chrono::steady_clock::now() - s_started;
    if (!s_ring) return;
    s_ring->record(size, caps, "heap_caps_malloc", "sim-task",
                   (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(uptime).count());
}

}  // namespace memory_tracking

#endif /* !ARDUINO */
