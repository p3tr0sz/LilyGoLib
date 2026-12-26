/**
 * @file  locked_resource.cpp
 * @brief A resource whose acquire and release run inside a lock (locked_resource.h).
 */
#include "locked_resource.h"

bool locked_resource_acquire(const app_resource_t *self, resource_error_t *error)
{
    const locked_resource_t *locked = (const locked_resource_t *)self->context;
    locked->lock();
    const bool ok = locked->inner->acquire(locked->inner, error);
    locked->unlock();
    return ok;
}

void locked_resource_release(const app_resource_t *self)
{
    const locked_resource_t *locked = (const locked_resource_t *)self->context;
    locked->lock();
    locked->inner->release(locked->inner);
    locked->unlock();
}
