#if defined(LVGL_HOST_TEST)
/**
 * @file  quiet_platform.cpp
 * @brief What core/ asks the watch for, in the LVGL tests: a log that a test can read, and enough internal RAM. The room
 *        for work is that of LVGL (lvgl_memory.cpp), so core/lifecycle/tests/fake_platform.cpp does not fit here.
 */
#include "quiet_platform.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/memory/memory_probe.h"

std::string &log_of_test()
{
    static std::string log;
    return log;
}

void lifecycle_log(const char *line) { (log_of_test() += line) += '\n'; }

internal_ram_t internal_ram_now(void)
{
    return { 40 * 1024, 20 * 1024 };
}

#endif /* LVGL_HOST_TEST */
