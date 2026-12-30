/**
 * @file  web_reboot.cpp
 * @brief The restart that the web desktop asks for, also with "reboot" in its terminal.
 */
#include "web_internal.h"

#if FACTORY_WEB

#include "wiring/leaving_wiring.h"

void web_reboot(void)
{
    save_before_leaving();
    web_plat_reboot();
}

#endif
