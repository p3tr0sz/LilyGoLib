/**
 * @file  open_app_lease.cpp
 * @brief The lease of the app that is open now (open_app_lease.h).
 */
#include "open_app_lease.h"

#include "app_lease.h"

#include <stdio.h>

static app_lease_t s_lease = APP_LEASE_EMPTY;
static char s_app[32];

bool open_app_lease_take(const char *app, const app_resource_t *const *resources, resource_error_t *error)
{
    snprintf(s_app, sizeof(s_app), "%s", app ? app : "");
    if (app_lease_acquire(&s_lease, resources, error)) return true;
    s_app[0] = '\0';
    return false;
}

void open_app_lease_return(void)
{
    app_lease_release(&s_lease);
    s_app[0] = '\0';
}

const app_resource_t *const *open_app_lease_held(void)
{
    return s_lease.held;
}

const char *open_app_lease_app(void)
{
    return s_app;
}
