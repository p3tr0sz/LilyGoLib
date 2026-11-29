/**
 * @file  lifecycle_test_platform.h
 * @brief The platform half of the lifecycle blocks for the host tests: internal RAM the test
 *        sets, and a log that keeps its lines so a test can read them back.
 */
#pragma once

#include <stddef.h>

void test_platform_set_ram(size_t free, size_t largest);
/* Every lifecycle_log() line since the last clear, one per line. */
const char *test_platform_log(void);
void test_platform_clear_log(void);
