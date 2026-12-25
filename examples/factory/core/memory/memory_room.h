/**
 * @file  memory_room.h
 * @brief Whether there is room for a piece of work, asked before it starts, by taking a block and giving it back.
 *
 * Work that runs out half way restarts the watch, and no catch helps: with nothing left the exception itself
 * finds no memory, and LVGL and the lock of a file restart at the first allocation that fails. Another task can
 * still take the memory between the question and the work, so ask right before it.
 */
#pragma once

#include <cstddef>

enum class MemoryKind {
    kAny,       /* what new and malloc() take: one kind, then the other */
    kPsram,     /* what LVGL takes and nothing else; new and malloc() find room there too */
};

/* `bytes`: everything the work holds at once, taken in one piece. Any task. */
bool memory_has_room_for(MemoryKind kind, size_t bytes);

/* A block for free(), or nullptr, which is not reported as a failed allocation. Implemented per platform in
 * services/memory/esp/ (the watch) and services/memory/sim/ (the simulator); the host tests link a fake. */
void *memory_trial_block(MemoryKind kind, size_t bytes);
