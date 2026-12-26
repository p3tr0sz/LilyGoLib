/**
 * @file  memory_fakes.h
 * @brief The watch around memory tracking, for host tests: where flash is, and the heap that reports failures.
 *        Its figures come from core/lifecycle/tests/fake_platform.h.
 */
#pragma once

#include "core/memory/failure_ring.h"

/* nullptr: the flash volume could not be mounted. */
void memory_fakes_set_flash_root(const char *root);
/* How often somebody wanted to know where it is, since the start. */
int memory_fakes_flash_asked();
/* The ring begin() handed to the heap; nullptr before. */
FailureRing *memory_fakes_ring();
