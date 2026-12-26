/**
 * @file  app_lease.cpp
 * @brief What one holder has taken, given back once (app_lease.h).
 */
#include "app_lease.h"

#include "resource_chain.h"

bool app_lease_acquire(app_lease_t *lease, const app_resource_t *const *resources,
                       resource_error_t *error)
{
    app_lease_release(lease);
    if (!resource_chain_acquire_list(resources, error)) return false;
    lease->held = resources;
    return true;
}

void app_lease_release(app_lease_t *lease)
{
    const app_resource_t *const *held = lease->held;
    lease->held = NULL;               /* first, so a release that re-enters finds nothing held */
    resource_chain_release_list(held);
}

bool app_lease_holds(const app_lease_t *lease)
{
    return lease->held != NULL && lease->held[0] != NULL;
}
