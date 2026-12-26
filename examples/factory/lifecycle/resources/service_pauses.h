/**
 * @file  service_pauses.h
 * @brief The services an app can pause while it is open, each as a resource: acquire pauses it and may refuse, release
 *        starts it again. UI thread.
 */
#pragma once

#include "../app_resource.h"

/* Scans of the desktop, Sentinel and Wardrive (services/background_scans/). */
extern const app_resource_t background_scans_paused;
