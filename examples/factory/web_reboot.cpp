/**
 * @file  web_reboot.cpp
 * @brief The restart that the web desktop asks for, also with "reboot" in its terminal.
 */
#include "web_internal.h"

#if FACTORY_WEB

#include "services/steps/steps.h"

void web_reboot(void)
{
    step_counter().save_now();
    web_plat_reboot();
}

#endif
