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
    SimPsram::Place place;      /* of a Large one */
};

bool take_figures(Header &block)
{
    if (block.kind == MemoryKind::Internal) return sim_ram_take(block.bytes);
    block.place = sim_psram().take(block.bytes);
    return block.place != SimPsram::Place::Nowhere;
}

void give_figures_back(const Header &block)
{
    if (block.kind == MemoryKind::Internal) sim_ram_give_back(block.bytes);
    else sim_psram().give_back(block.bytes, block.place);
}

class SimHeap final : public AppHeap {
public:
    internal_ram_t internal_ram() override { return internal_ram_now(); }
    bool has_large(size_t bytes) override { return sim_psram().has_room(bytes); }

    void *take(size_t bytes, MemoryKind kind) override
    {
        Header taken{ bytes, kind, SimPsram::Place::Nowhere };
        if (!take_figures(taken)) {
            memory_tracking::sim_fail_allocation(bytes, kind == MemoryKind::Internal ? INTERNAL_CAPS : LARGE_CAPS);
            return nullptr;
        }
        Header *const header = static_cast<Header *>(malloc(sizeof(Header) + bytes));
        if (!header) abort();       /* the desktop's memory is not what is being simulated */
        *header = taken;
        s_blocks++;
        return memset(header + 1, 0xA5, bytes);     /* used before, as on the watch */
    }

    void give_back(void *block) override
    {
        Header *const header = static_cast<Header *>(block) - 1;
        give_figures_back(*header);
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
