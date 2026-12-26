/**
 * @file  announced_pause.cpp
 * @brief Pauses what a gate runs, and says so first (announced_pause.h).
 */
#include "announced_pause.h"

bool announced_pause_tell(const app_resource_t *self, resource_error_t *error)
{
    (void)error;
    const auto *pause = static_cast<const AnnouncedPause *>(self->context);
    if (resource_gate_running(pause->gate)) pause->announce(self->name);
    return true;
}

void announced_pause_forget(const app_resource_t *self)
{
    (void)self;
}
