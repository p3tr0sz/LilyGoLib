/**
 * @file  app_lease.h
 * @brief What one holder — an open app, a web tool — has taken: a resource list acquired all or
 *        nothing (resource_chain.h) and given back once.
 *
 * A NULL list is a light app: the lease succeeds and holds nothing. Releasing twice, or without
 * an acquire, does nothing. Acquiring while something is held gives the old list back first.
 */
#pragma once

#include "app_resource.h"

typedef struct {
    const app_resource_t *const *held;   /* the list taken; NULL when nothing is held */
} app_lease_t;

#define APP_LEASE_EMPTY { NULL }

bool app_lease_acquire(app_lease_t *lease, const app_resource_t *const *resources,
                       resource_error_t *error);
void app_lease_release(app_lease_t *lease);
bool app_lease_holds(const app_lease_t *lease);
