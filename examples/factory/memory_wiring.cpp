/**
 * @file  memory_wiring.cpp
 * @brief Connects memory tracking to the rest of the firmware (memory_wiring.h).
 */
#include "memory_wiring.h"

#include "hal_interface.h"
#include "lifecycle/lifecycle_log.h"
#include "lifecycle/ram_watch.h"
#include "services/memory/memory.h"
#if FACTORY_WEB
#include "web_tools.h"
#endif

static void tell_memory_is_low(const char *title, const char *text)
{
#if FACTORY_WEB
    web_notify_raise(title, text, "warn", true, true);      /* on the UI thread, as poll() is */
#else
    ui_msg_pop_up(title, text);
#endif
}

void memory_tracking_connect(void)
{
    memory_tracking::begin({ lifecycle_log, tell_memory_is_low });
    ram_watch_set_observer(&memory_tracking::app_observer());
}
