/**
 * @file  open_app_memory.h
 * @brief The memory of the app that is open: is there as much as it needs, its buffers until it has closed, and the
 *        reserve that lets it close.
 */
#pragma once

#include "app_buffers.h"
#include "app_description.h"
#include "closing_reserve.h"

/* One line a person can read: "Not enough memory (31 KB free, 40 KB needed)." */
struct MemoryRefusal {
    char text[80];
};

class OpenAppMemory {
public:
    /* What LVGL takes to build a page, asked for before it starts: when it gets none, it restarts the watch. Of 36
     * apps the largest took 60 KB in the simulator, whose pointers are twice as long as the watch's. A page that
     * needs far more asks for itself before it builds. */
    static constexpr size_t ROOM_FOR_PAGE = 64 * 1024;

    explicit OpenAppMemory(AppHeap &heap) : heap_(heap), reserve_(heap), buffers_(heap) {}

    /* false: the app cannot open, `refusal` says why, and nothing is held. */
    bool take(const AppDescription &app, MemoryRefusal &refusal);

    /* When closing begins, and before anything else of it. Taken again when the app stays open after all. */
    void free_reserve() { reserve_.release(); }
    void keep_reserve() { reserve_.take(); }

    /* Does nothing when nothing is held. */
    void give_back();

    /* What the app gets. Without a buffer in it once they are given back. */
    const AppMemory &buffers() const { return buffers_; }

private:
    bool has_needed(const AppDescription &app, MemoryRefusal &refusal);
    bool take_reserve(MemoryRefusal &refusal);
    bool take_buffers(const AppDescription &app, MemoryRefusal &refusal);
    bool has_room_for_page(MemoryRefusal &refusal);

    AppHeap &heap_;
    ClosingReserve reserve_;
    AppBuffers buffers_;
};
