#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_platform.cpp
 * @brief The platform half of the lifecycle blocks for the host tests (lifecycle_test_platform.h).
 */
#include "lifecycle_test_platform.h"

#include "../lifecycle/lifecycle_log.h"
#include "../core/memory/memory_probe.h"

#include <string>

static internal_ram_t s_ram = { 40 * 1024, 20 * 1024 };
static std::string s_log;

internal_ram_t internal_ram_now(void)
{
    return s_ram;
}

void lifecycle_log(const char *line)
{
    s_log += line;
    s_log += '\n';
}

void test_platform_set_ram(size_t free, size_t largest)
{
    s_ram.free = free;
    s_ram.largest = largest;
}

const char *test_platform_log(void)
{
    return s_log.c_str();
}

void test_platform_clear_log(void)
{
    s_log.clear();
}

#endif /* LIFECYCLE_HOST_TEST */
