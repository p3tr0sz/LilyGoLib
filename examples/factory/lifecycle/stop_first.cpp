/**
 * @file  stop_first.cpp
 * @brief A resource that refuses while someone else holds what the next parts need (stop_first.h).
 */
#include "stop_first.h"

bool stop_first_acquire(const app_resource_t *self, resource_error_t *error)
{
    const stop_first_t *check = (const stop_first_t *)self->context;
    const char *holder = check->holder();
    if (!holder || !holder[0]) return true;
    resource_error_set(error, "Stop %s first.", holder);
    return false;
}

void stop_first_release(const app_resource_t *self)
{
    (void)self;
}
