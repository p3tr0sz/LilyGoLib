/**
 * @file  service_pauses.cpp
 * @brief The services an app can pause (service_pauses.h).
 */
#include "service_pauses.h"

#include "services/background_scans/background_scans.h"

static bool pause_scans(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    if (background_scans_pause()) return true;
    resource_error_set(error, "A scan for the web desktop is running. Try again.");
    return false;
}

static void resume_scans(const app_resource_t *self)
{
    (void)self;
    background_scans_resume();
}

const app_resource_t background_scans_paused = { "Background scans paused", pause_scans, resume_scans, NULL };
