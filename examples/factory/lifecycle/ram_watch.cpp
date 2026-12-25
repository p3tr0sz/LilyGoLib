/**
 * @file  ram_watch.cpp
 * @brief Logs internal RAM when an app opens and when it closes (ram_watch.h).
 */
#include "ram_watch.h"

#include "lifecycle_log.h"
#include "../core/memory/app_ram_observer.h"
#include "../core/memory/memory_probe.h"

#include <stdio.h>

static bool s_open = false;
static char s_app[32];
static internal_ram_t s_at_open;
static AppRamObserver *s_observer = nullptr;

void ram_watch_set_observer(AppRamObserver *observer)
{
    s_observer = observer;
}

void ram_watch_app_opened(const char *app)
{
    s_at_open = internal_ram_now();
    snprintf(s_app, sizeof(s_app), "%s", app ? app : "");
    s_open = true;

    char line[96];
    snprintf(line, sizeof(line), "open '%s': free_internal=%u largest_internal=%u", s_app,
             (unsigned)s_at_open.free, (unsigned)s_at_open.largest);
    lifecycle_log(line);
    if (s_observer) s_observer->app_opened(s_app, s_at_open);
}

void ram_watch_app_refused(const char *reason)
{
    if (!s_open) return;
    s_open = false;

    char line[128];
    snprintf(line, sizeof(line), "refused '%s': %s", s_app, reason ? reason : "");
    lifecycle_log(line);
    if (s_observer) s_observer->app_refused();
}

void ram_watch_app_closed(void)
{
    if (!s_open) return;
    s_open = false;

    const internal_ram_t now = internal_ram_now();
    const long change = (long)now.free - (long)s_at_open.free;
    char line[112];
    snprintf(line, sizeof(line), "close '%s': free_internal=%u (%+ld since open) largest_internal=%u",
             s_app, (unsigned)now.free, change, (unsigned)now.largest);
    lifecycle_log(line);
    if (s_observer) s_observer->app_closed();
}
