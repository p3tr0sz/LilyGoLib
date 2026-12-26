/**
 * @file  paused_services.cpp
 * @brief The services an app wants to rest while it is open (paused_services.h).
 */
#include "paused_services.h"

static const PausedServices *of(const app_resource_t *self)
{
    return static_cast<const PausedServices *>(self->context);
}

static bool may_pause(Services chosen, resource_error_t *error)
{
    for (const ServicePause &pause : SERVICE_PAUSES) {
        if (!pause.question || !chosen.has(pause.service)) continue;
        if (!pause.question->acquire(pause.question, error)) return false;
        pause.question->release(pause.question);
    }
    return true;
}

/* The first `count` of the table, the last of them first. */
static void resume(Services chosen, size_t count)
{
    while (count-- > 0) {
        const ServicePause &pause = SERVICE_PAUSES[count];
        if (chosen.has(pause.service)) pause.paused->release(pause.paused);
    }
}

bool paused_services_acquire(const app_resource_t *self, resource_error_t *error)
{
    const Services chosen = of(self)->services;
    if (!may_pause(chosen, error)) return false;
    for (size_t i = 0; i < SERVICE_PAUSE_COUNT; i++) {
        const ServicePause &pause = SERVICE_PAUSES[i];
        if (!chosen.has(pause.service) || pause.paused->acquire(pause.paused, error)) continue;
        resume(chosen, i);
        return false;
    }
    return true;
}

void paused_services_release(const app_resource_t *self)
{
    resume(of(self)->services, SERVICE_PAUSE_COUNT);
}

static bool is_pause(const app_resource_t *resource)
{
    return resource->acquire == paused_services_acquire;
}

const PausedServices *paused_services_of(const app_resource_t *const *resources)
{
    return resources && resources[0] && is_pause(resources[0]) ? of(resources[0]) : nullptr;
}

static bool is_used_by(const app_resource_t *resource, const ServicePause &pause)
{
    for (const app_resource_t *user : pause.used_by) {
        if (user && user == resource) return true;
    }
    return false;
}

const char *paused_services_problem(const app_resource_t *const *resources)
{
    if (!resources || !resources[0]) return nullptr;
    const PausedServices *quiet = paused_services_of(resources);
    for (const app_resource_t *const *entry = resources + 1; *entry; entry++) {
        if (is_pause(*entry)) return "a pause has to be the first entry, and the only pause";
        for (const ServicePause &pause : SERVICE_PAUSES) {
            if (quiet && quiet->services.has(pause.service) && is_used_by(*entry, pause)) return "it pauses a service that it uses";
        }
    }
    return nullptr;
}
