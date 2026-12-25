/**
 * @file  lifecycle_test_platform.h
 * @brief The platform half of the lifecycle blocks for the host tests: internal RAM and room for work
 *        that the test sets, and a log that keeps its lines so a test can read them back.
 */
#pragma once

#include "core/memory/memory_room.h"

#include <stddef.h>

void test_platform_set_ram(size_t free, size_t largest);
/* The largest block of a kind that memory_trial_block() finds; SIZE_MAX at the start. With NoMemory
 * (core/memory/tests/allocation_control.h) it finds none. */
void test_platform_set_room(MemoryKind kind, size_t largest);
/* Every lifecycle_log() line since the last clear, one per line. */
const char *test_platform_log(void);
void test_platform_clear_log(void);
