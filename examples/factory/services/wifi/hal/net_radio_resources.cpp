/**
 * @file  net_radio_resources.cpp
 * @brief What Net Radio holds while it is open (wifi_resource.h).
 */
#include "../wifi_resource.h"

#include "core/lifecycle/watch_parts.h"

const app_resource_t *const net_radio_app_resources[] = { &wifi_required, &speaker_part.for_apps, NULL };
