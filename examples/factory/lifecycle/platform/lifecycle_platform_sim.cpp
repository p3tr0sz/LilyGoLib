/**
 * @file  lifecycle_platform_sim.cpp
 * @brief What the lifecycle blocks need from the simulator: internal RAM (a typical watch's
 *        figure, the desktop has no such limit) and the log.
 */
#ifndef ARDUINO

#include "../lifecycle_log.h"
#include "../memory_probe.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_internal.h"
#endif

#include <stdio.h>

internal_ram_t internal_ram_now(void)
{
    internal_ram_t ram;
    ram.free = 40 * 1024;
    ram.largest = 20 * 1024;
    return ram;
}

void lifecycle_log(const char *line)
{
    printf("[lifecycle] %s\n", line);
    fflush(stdout);
#if FACTORY_WEB
    web_log_add(line);
#endif
}

#endif /* !ARDUINO */
