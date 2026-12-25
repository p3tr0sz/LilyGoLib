/**
 * @file  open_app_memory.h
 * @brief The memory of the app that is open: is there as much as it declares, and its buffers until it has closed.
 */
#pragma once

#include "app_buffers.h"
#include "app_description.h"

/* One line a person can read: "Not enough memory (31 KB free, 40 KB needed)." */
struct MemoryRefusal {
    char text[80];
};

class OpenAppMemory {
public:
    explicit OpenAppMemory(AppHeap &heap) : heap_(heap), buffers_(heap) {}

    /* false: the app cannot open, `refusal` says why, and nothing is held. */
    bool take(const AppDescription &app, MemoryRefusal &refusal);

    /* Does nothing when nothing is held. */
    void give_back() { buffers_.free_all(); }

    /* What the app gets. Without a buffer in it once they are given back. */
    const AppMemory &buffers() const { return buffers_; }

private:
    bool has_needed(const AppDescription &app, MemoryRefusal &refusal);

    AppHeap &heap_;
    AppBuffers buffers_;
};
