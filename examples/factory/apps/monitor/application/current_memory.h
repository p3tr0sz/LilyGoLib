/**
 * @file  current_memory.h
 * @brief The memory of this watch as it is now, for the Monitor's screen and its web route alike.
 */
#pragma once

#include "core/memory/memory_snapshot.h"

/* UI thread. false: there is no memory left for the copy. */
bool current_memory(MemorySnapshot &out);
