/**
 * @file  saved_want.cpp
 * @brief A user's switch that holds wants while on, saved for the next boot (saved_want.h).
 */
#include "saved_want.h"

#include "lifecycle_log.h"

#include <stdio.h>

static void take_wants(saved_want_t *sw)
{
    if (app_lease_holds(&sw->lease)) return;
    resource_error_t error;
    if (app_lease_acquire(&sw->lease, sw->wants, &error)) return;
    char line[128];
    snprintf(line, sizeof(line), "%s: %s", sw->holder, error.message);
    lifecycle_log(line);
}

void saved_want_restore(saved_want_t *sw)
{
    bool on = true;
    if (!sw->load(&on)) on = true;
    sw->on = on;
    if (on) take_wants(sw);
}

void saved_want_turn_on(saved_want_t *sw)
{
    if (!sw->on) sw->save(true);
    sw->on = true;
    take_wants(sw);
}

void saved_want_turn_off(saved_want_t *sw)
{
    if (sw->on) sw->save(false);
    sw->on = false;
    app_lease_release(&sw->lease);
}

bool saved_want_is_on(const saved_want_t *sw)
{
    return sw->on;
}
