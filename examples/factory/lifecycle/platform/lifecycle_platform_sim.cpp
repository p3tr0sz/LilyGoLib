/**
 * @file  lifecycle_platform_sim.cpp
 * @brief What the lifecycle blocks need from the simulator: the log.
 */
#ifndef ARDUINO

#include "../lifecycle_log.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_internal.h"
#endif

#include <stdio.h>

void lifecycle_log(const char *line)
{
    printf("[lifecycle] %s\n", line);
    fflush(stdout);
#if FACTORY_WEB
    web_log_add(line);
#endif
}

#endif /* !ARDUINO */
