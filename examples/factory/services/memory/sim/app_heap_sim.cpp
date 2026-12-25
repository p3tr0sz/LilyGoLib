/**
 * @file  app_heap_sim.cpp
 * @brief The simulator's memory for the declared buffers of apps (core/app/app_heap.h): the desktop's, which runs
 *        out by the figures that a test sets.
 */
#ifndef ARDUINO

#include "../memory.h"
#include "core/app/app_heap.h"
#include "sim_ram.h"

#include <atomic>
#include <cstdlib>
#include <cstring>

namespace {

/* What the watch asks for (esp/app_heap_esp.cpp), as the list of failed allocations shows it. */
constexpr uint32_t INTERNAL_CAPS = 0x80c;
constexpr uint32_t LARGE_CAPS = 0x404;

std::atomic<int> s_blocks{0};

/* In front of every block, for when it comes back. */
struct alignas(std::max_align_t) Header {
    size_t bytes;
    MemoryKind kind;
};

bool take_figures(size_t bytes, MemoryKind kind)
{
    return kind == MemoryKind::Internal ? sim_ram_take(bytes) : sim_psram_take(bytes);
}

void give_figures_back(size_t bytes, MemoryKind kind)
{
    kind == MemoryKind::Internal ? sim_ram_give_back(bytes) : sim_psram_give_back(bytes);
}

class SimHeap final : public AppHeap {
public:
    internal_ram_t internal_ram() override { return internal_ram_now(); }
    bool has_large(size_t bytes) override { return sim_psram_has_room(bytes); }

    void *take(size_t bytes, MemoryKind kind) override
    {
        if (!take_figures(bytes, kind)) {
            memory_tracking::sim_fail_allocation(bytes, kind == MemoryKind::Internal ? INTERNAL_CAPS : LARGE_CAPS);
            return nullptr;
        }
        Header *const header = static_cast<Header *>(malloc(sizeof(Header) + bytes));
        if (!header) abort();       /* the desktop's memory is not what is being simulated */
        *header = { bytes, kind };
        s_blocks++;
        return memset(header + 1, 0xA5, bytes);     /* used before, as on the watch */
    }

    void give_back(void *block) override
    {
        Header *const header = static_cast<Header *>(block) - 1;
        give_figures_back(header->bytes, header->kind);
        s_blocks--;
        free(header);
    }
};

}   // namespace

AppHeap &app_heap()
{
    static SimHeap heap;
    return heap;
}

namespace memory_tracking {

int sim_app_blocks()
{
    return s_blocks;
}

}  // namespace memory_tracking

#endif /* !ARDUINO */
