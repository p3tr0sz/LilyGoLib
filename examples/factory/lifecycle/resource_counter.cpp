/**
 * @file  resource_counter.cpp
 * @brief A shared resource, up while it has holders (resource_counter.h).
 */
#include "resource_counter.h"

static resource_counter_t *counter_of(const app_resource_t *self)
{
    return (resource_counter_t *)self->context;
}

bool resource_counter_acquire(const app_resource_t *self, resource_error_t *error)
{
    resource_counter_t *counter = counter_of(self);
    if (counter->holders == UINT8_MAX) {
        resource_error_set(error, "%s is busy.", self->name);
        return false;
    }
    if (counter->holders == 0) {
        const app_resource_t *inner = counter->inner;
        if (!inner->acquire(inner, error)) return false;
    }
    counter->holders++;
    return true;
}

void resource_counter_release(const app_resource_t *self)
{
    resource_counter_t *counter = counter_of(self);
    if (counter->holders == 0) return;
    counter->holders--;
    if (counter->holders == 0) {
        const app_resource_t *inner = counter->inner;
        inner->release(inner);
    }
}

uint8_t resource_counter_holders(const app_resource_t *self)
{
    return counter_of(self)->holders;
}
