/**
 * @file  wifi_list_app_resources.cpp
 * @brief What WiFi and WiFi Analyzer hold while they are open (wifi_resource.h).
 */
#include "../wifi_resource.h"

#include "core/lifecycle/paused_services.h"

static constexpr PausedServices s_quiet(Service::BackgroundScans);

const app_resource_t *const wifi_list_app_resources[] = { &s_quiet.while_open, &wifi_required, NULL };
