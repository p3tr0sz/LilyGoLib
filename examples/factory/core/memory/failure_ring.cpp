/**
 * @file  failure_ring.cpp
 * @brief Failed allocations on their way to the UI thread (failure_ring.h).
 */
#include "failure_ring.h"

/* Turn numbers wrap around at 2^32; the slots stay in step only if their count divides that. */
static_assert((FailureRing::kSlots & (FailureRing::kSlots - 1)) == 0, "a power of two");

/* A plain loop, so that nothing here depends on what a library's string function does inside malloc(). */
static void copy_name(char (&out)[AllocationFailure::kTaskNameSize], const char *name)
{
    size_t length = 0;
    for (; name && name[length] && length + 1 < sizeof(out); length++) out[length] = name[length];
    out[length] = '\0';
}

FailureRing::FailureRing()
{
    for (uint32_t i = 0; i < kSlots; i++) slots_[i].turn.store(i, std::memory_order_relaxed);
}

bool FailureRing::claim_oldest(uint32_t turn)
{
    if (slots_[turn % kSlots].turn.load(std::memory_order_acquire) != turn + 1) return false;
    return read_turn_.compare_exchange_strong(turn, turn + 1, std::memory_order_acq_rel);
}

void FailureRing::record(size_t size, uint32_t caps, const char *function, const char *task, uint32_t uptime_ms)
{
    /* Bounded: whoever is in the way may be a task this one has interrupted, which cannot go on meanwhile. */
    for (uint32_t attempt = 0; attempt < 2 * kSlots; attempt++) {
        uint32_t turn = write_turn_.load(std::memory_order_acquire);
        Slot &slot = slots_[turn % kSlots];
        const int32_t ahead = (int32_t)(slot.turn.load(std::memory_order_acquire) - turn);
        if (ahead < 0 && claim_oldest(turn - kSlots)) {     /* full: this slot holds the oldest */
            dropped_.fetch_add(1, std::memory_order_relaxed);
            slot.turn.store(turn, std::memory_order_release);
        }
        if (ahead != 0) continue;                           /* or another writer took this turn */
        if (!write_turn_.compare_exchange_strong(turn, turn + 1, std::memory_order_acq_rel)) continue;
        slot.failure.size = size;
        slot.failure.caps = caps;
        slot.failure.function = function ? function : "";
        copy_name(slot.failure.task, task);
        slot.failure.uptime_ms = uptime_ms;
        slot.turn.store(turn + 1, std::memory_order_release);
        return;
    }
    dropped_.fetch_add(1, std::memory_order_relaxed);
}

bool FailureRing::take(AllocationFailure &out)
{
    for (;;) {
        const uint32_t turn = read_turn_.load(std::memory_order_acquire);
        if (claim_oldest(turn)) {
            Slot &slot = slots_[turn % kSlots];
            out = slot.failure;
            slot.turn.store(turn + kSlots, std::memory_order_release);     /* free for the next round */
            return true;
        }
        /* Unchanged: nothing (finished) to take. Changed: a writer dropped that one, look at the next. */
        if (read_turn_.load(std::memory_order_acquire) == turn) return false;
    }
}
