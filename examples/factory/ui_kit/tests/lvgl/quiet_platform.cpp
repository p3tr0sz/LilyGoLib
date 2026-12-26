#if defined(LVGL_HOST_TEST)
/**
 * @file  quiet_platform.cpp
 * @brief What core/ asks the watch for, in the LVGL tests: a log that nobody reads, and enough internal RAM. The room
 *        for work is that of LVGL (lvgl_memory.cpp), so core/lifecycle/tests/fake_platform.cpp does not fit here.
 */
#include "core/lifecycle/lifecycle_log.h"
#include "core/memory/memory_probe.h"

void lifecycle_log(const char *) {}

internal_ram_t internal_ram_now(void)
{
    return { 40 * 1024, 20 * 1024 };
}

#endif /* LVGL_HOST_TEST */
