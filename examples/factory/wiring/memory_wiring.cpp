/**
 * @file  memory_wiring.cpp
 * @brief Connects memory tracking to the rest of the firmware (memory_wiring.h).
 */
#include "memory_wiring.h"

#include "hal_interface.h"
#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/ram_watch.h"
#include "services/memory/memory.h"
#if FACTORY_WEB
#include "web_tools.h"
#endif

static bool tell_memory_is_low(const char *title, const char *text)
{
    if (ui_msg_is_open()) return false;      /* a second message would not be shown, yet be kept in the list */
#if FACTORY_WEB
    web_notify_raise(title, text, "warn", true, true);      /* on the UI thread, as poll() is */
#else
    ui_msg_pop_up(title, text);
#endif
    ui_msg_let_display_go_dark();            /* nobody may be there, and it stays until it is closed */
    return true;
}

void memory_tracking_connect(void)
{
    memory_tracking::begin({ lifecycle_log, tell_memory_is_low });
    ram_watch_set_observer(&memory_tracking::app_observer());
}
