/**
 * @file  current_memory.cpp
 * @brief The memory of this watch as it is now (current_memory.h).
 */
#include "current_memory.h"

#include "services/memory/memory.h"

bool current_memory(MemorySnapshot &out)
{
    return memory_tracking::snapshot(out);
}
