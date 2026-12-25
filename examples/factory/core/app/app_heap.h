/**
 * @file  app_heap.h
 * @brief Where the memory of apps comes from: how much there is, taking a block, giving it back.
 *
 * Implemented in services/memory/esp/ (the watch) and services/memory/sim/ (the simulator); the tests have one that
 * runs out on request. UI thread only.
 */
#pragma once

#include "app_buffer.h"
#include "core/memory/memory_probe.h"

class AppHeap {
public:
    /* What take() could give as Internal. The watch has up to 8 KB more that DMA cannot use, and the Memory page counts
     * them, so a refusal can show a smaller figure than that page. */
    virtual internal_ram_t internal_ram() = 0;

    /* Is there a Large piece of this size right now? A question and no promise: another task can take it before it
     * is used. A no is not listed as a failed allocation. */
    virtual bool has_large(size_t bytes) = 0;

    /* nullptr: there is no piece that large. Never throws, and never takes the other kind instead. What is
     * in the block is left over from its last use. */
    virtual void *take(size_t bytes, MemoryKind kind) = 0;
    virtual void give_back(void *block) = 0;

protected:
    ~AppHeap() = default;
};

/* The one of this watch, or of the simulator. */
AppHeap &app_heap();
