/**
 * @file  failure_ring.h
 * @brief Failed allocations on their way from the task that failed to the UI thread.
 *
 * record() runs inside the failing malloc(), on any task and either core, so it never allocates, logs, locks
 * or waits. The slots are fixed; when all are full the oldest entry makes room and is counted as dropped.
 *
 * Each slot carries a turn number (a bounded queue after D. Vyukov): a writer claims a slot by moving
 * `write_turn_` on, fills it, and only then publishes it by moving the slot's own turn on. A writer that is
 * interrupted half way holds up the reader, never another writer: one that finds no free slot after a few
 * tries gives up its own entry, which is counted too.
 */
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

struct AllocationFailure {
    static constexpr size_t kTaskNameSize = 16;    /* as FreeRTOS, with the final 0 */

    size_t size;                 /* bytes asked for */
    uint32_t caps;               /* the kind of memory asked for (MALLOC_CAP_*) */
    const char *function;        /* the allocator that failed: a string literal, kept by pointer */
    char task[kTaskNameSize];    /* copied: the task may be gone when this is read */
    uint32_t uptime_ms;
};

class FailureRing {
public:
    static constexpr uint32_t kSlots = 16;

    FailureRing();

    /* Any task. `function` must stay valid for good; `task` is copied. */
    void record(size_t size, uint32_t caps, const char *function, const char *task, uint32_t uptime_ms);

    /* The oldest entry, or false when there is none. */
    bool take(AllocationFailure &out);

    /* Entries lost because all slots were full, since the start. Any task. */
    uint32_t dropped() const { return dropped_.load(std::memory_order_relaxed); }

private:
    struct Slot {
        std::atomic<uint32_t> turn;
        AllocationFailure failure;
    };

    /* false: not claimed, because it is empty, still being written or already being taken. */
    bool claim_oldest(uint32_t turn);

    std::array<Slot, kSlots> slots_;
    std::atomic<uint32_t> write_turn_{0};
    std::atomic<uint32_t> dropped_{0};
    std::atomic<uint32_t> read_turn_{0};        /* writers move it too, to drop the oldest */
};
