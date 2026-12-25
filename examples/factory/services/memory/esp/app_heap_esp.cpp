/**
 * @file  app_heap_esp.cpp
 * @brief The watch's memory for the declared buffers of apps (core/app/app_heap.h).
 *
 * A buffer that does not fit is a failed allocation like any other: the heap reports it (memory_esp.cpp), so the
 * Memory page shows its size and kind next to the refusal.
 */
#ifdef ARDUINO

#include "core/app/app_heap.h"
#include "core/memory/memory_room.h"

#include <esp_heap_caps.h>

namespace {

/* 8BIT: of memory that can be read byte by byte. Each of the two asks for one kind only, so nothing falls back. */
constexpr uint32_t INTERNAL_CAPS = MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT;
constexpr uint32_t LARGE_CAPS = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;

class WatchHeap final : public AppHeap {
public:
    internal_ram_t internal_ram() override
    {
        return { heap_caps_get_free_size(INTERNAL_CAPS), heap_caps_get_largest_free_block(INTERNAL_CAPS) };
    }

    bool has_large(size_t bytes) override { return memory_has_room_for(HeapToAsk::kPsram, bytes); }

    void *take(size_t bytes, MemoryKind kind) override
    {
        return heap_caps_malloc(bytes, kind == MemoryKind::Internal ? INTERNAL_CAPS : LARGE_CAPS);
    }

    void give_back(void *block) override { heap_caps_free(block); }
};

}   // namespace

AppHeap &app_heap()
{
    static WatchHeap heap;
    return heap;
}

#endif /* ARDUINO */
