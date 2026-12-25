/**
 * @file  memory_platform.h
 * @brief What memory tracking needs from the platform besides internal_ram_now(): esp/ and sim/ implement it.
 */
#pragma once

#include "core/memory/failure_ring.h"

/* From now on every failed allocation is recorded in `ring`, on the task it failed on. */
void memory_platform_watch_failures(FailureRing &ring);
