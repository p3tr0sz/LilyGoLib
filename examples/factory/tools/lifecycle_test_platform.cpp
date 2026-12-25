#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_platform.cpp
 * @brief The platform half of the lifecycle blocks for the host tests (lifecycle_test_platform.h).
 */
#include "lifecycle_test_platform.h"

#include "../lifecycle/lifecycle_log.h"
#include "../core/memory/memory_probe.h"

#include <new>
#include <string>

static size_t s_room_any = SIZE_MAX, s_room_psram = SIZE_MAX;
static internal_ram_t s_ram = { 40 * 1024, 20 * 1024 };
static std::string s_log;

internal_ram_t internal_ram_now(void)
{
    return s_ram;
}

void *memory_trial_block(MemoryKind kind, size_t bytes)
{
    if (bytes > (kind == MemoryKind::kPsram ? s_room_psram : s_room_any)) return nullptr;
    return operator new(bytes, std::nothrow);          /* which NoMemory refuses; from malloc(), so for free() */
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

void test_platform_set_room(MemoryKind kind, size_t largest)
{
    (kind == MemoryKind::kPsram ? s_room_psram : s_room_any) = largest;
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
