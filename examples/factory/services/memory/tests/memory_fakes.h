/**
 * @file  memory_fakes.h
 * @brief The watch around memory tracking, for host tests: where flash is, and the heap that reports failures.
 *        Its figures come from tools/lifecycle_test_platform.h.
 */
#pragma once

#include "core/memory/failure_ring.h"

/* nullptr: the flash volume could not be mounted. */
void memory_fakes_set_flash_root(const char *root);
/* The ring begin() handed to the heap; nullptr before. */
FailureRing *memory_fakes_ring();
