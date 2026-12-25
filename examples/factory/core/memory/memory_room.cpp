/**
 * @file  memory_room.cpp
 * @brief Whether there is room for a piece of work (memory_room.h).
 */
#include "memory_room.h"

#include <cstdlib>

bool memory_has_room_for(MemoryKind kind, size_t bytes)
{
    void *const block = memory_trial_block(kind, bytes);
    free(block);
    return block != nullptr;
}
