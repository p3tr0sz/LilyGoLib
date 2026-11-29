/**
 * @file  resource_counter.cpp
 * @brief A shared resource, up while it has holders (resource_counter.h).
 */
#include "resource_counter.h"

static resource_counter_t *counter_of(const app_resource_t *self)
{
    return (resource_counter_t *)self->context;
}

/* holders is atomic only so the dev-hook reader does not data-race the scan task (resource_counter.h);
 * the read-modify-write stays single-writer, so relaxed loads/stores are enough. */
bool resource_counter_acquire(const app_resource_t *self, resource_error_t *error)
{
    resource_counter_t *counter = counter_of(self);
    uint8_t holders = counter->holders.load(std::memory_order_relaxed);
    if (holders == UINT8_MAX) {
        resource_error_set(error, "%s is busy.", self->name);
        return false;
    }
    if (holders == 0) {
        const app_resource_t *inner = counter->inner;
        if (!inner->acquire(inner, error)) return false;
    }
    counter->holders.store(holders + 1, std::memory_order_relaxed);
    return true;
}

void resource_counter_release(const app_resource_t *self)
{
    resource_counter_t *counter = counter_of(self);
    uint8_t holders = counter->holders.load(std::memory_order_relaxed);
    if (holders == 0) return;
    holders--;
    counter->holders.store(holders, std::memory_order_relaxed);
    if (holders == 0) {
        const app_resource_t *inner = counter->inner;
        inner->release(inner);
    }
}

uint8_t resource_counter_holders(const app_resource_t *self)
{
    return counter_of(self)->holders.load(std::memory_order_relaxed);
}
