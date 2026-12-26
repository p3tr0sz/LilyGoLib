#if defined(AUDIO_PLAYER_HOST_TEST)
/**
 * @file  other_services.cpp
 * @brief What service_pauses.cpp pauses besides audio. Only its names are needed here.
 */
#include "lifecycle/resources/pause_messages.h"
#include "lifecycle/resources/web_link_gate.h"
#include "lifecycle/resources/wifi_pause.h"
#include "lifecycle/resources/wifi_resource.h"
#include "services/background_scans/background_scans.h"

bool background_scans_pause(void) { return true; }
void background_scans_resume(void) {}
void tell_desktop_wifi_pauses(const char *) {}
void tell_desktop_it_pauses(const char *) {}

resource_gate_t web_link_gate = RESOURCE_GATE_INIT(nullptr);
resource_gate_t wifi_gate = RESOURCE_GATE_INIT(nullptr);
const app_resource_t wifi_required = {};
const app_resource_t wifi_may_pause = {};
const app_resource_t wifi_web_link_dropped = {};
const app_resource_t web_link_dropped = {};

#endif /* AUDIO_PLAYER_HOST_TEST */
