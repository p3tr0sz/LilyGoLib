/**
 * @file  lifecycle_platform_sim.cpp
 * @brief What the lifecycle blocks need from the simulator: the log.
 */
#ifndef ARDUINO

#include "services/web_desktop/web_log.h"
#include "core/lifecycle/lifecycle_log.h"

#include "hal_interface.h"   /* FACTORY_WEB */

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
