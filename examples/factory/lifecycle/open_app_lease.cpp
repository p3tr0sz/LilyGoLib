/**
 * @file  open_app_lease.cpp
 * @brief The lease of the app that is open now (open_app_lease.h).
 */
#include "open_app_lease.h"

#include "app_lease.h"

static app_lease_t s_lease = APP_LEASE_EMPTY;

bool open_app_lease_take(const app_resource_t *const *resources, resource_error_t *error)
{
    return app_lease_acquire(&s_lease, resources, error);
}

void open_app_lease_return(void)
{
    app_lease_release(&s_lease);
}

const app_resource_t *const *open_app_lease_held(void)
{
    return s_lease.held;
}
