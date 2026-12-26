/**
 * @file  service_pauses.cpp
 * @brief The services an app can pause (service_pauses.h).
 */
#include "../service_pauses.h"

#include "services/web_desktop/pause_messages.h"
#include "services/web_desktop/web_link_gate.h"
#include "services/wifi/wifi_pause.h"
#include "services/wifi/wifi_resource.h"
#include "core/lifecycle/announced_pause.h"
#include "core/lifecycle/paused_services.h"
#include "services/audio/audio_pause.h"
#include "core/lifecycle/refusal_switch.h"
#include "core/lifecycle/resource_chain.h"
#include "core/lifecycle/watch_parts.h"
#include "services/background_scans/background_scans.h"

/* ---------------------------------------------------------------- background scans */

static bool pause_scans(const app_resource_t *self, resource_error_t *error)
{
    if (!refusal_switch_take(self->name) && background_scans_pause()) return true;
    resource_error_set(error, "A scan for the web desktop is running. Try again.");
    return false;
}

static void resume_scans(const app_resource_t *self)
{
    (void)self;
    background_scans_resume();
}

const app_resource_t background_scans_paused = { "Background scans paused", pause_scans, resume_scans, NULL };

/* ---------------------------------------------------------------- audio */

static bool pause_player(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    if (audio_pause()) return true;
    resource_error_set(error, "A sound is still playing. Try again.");
    return false;
}

static void resume_player(const app_resource_t *self)
{
    (void)self;
    audio_resume();
}

static const app_resource_t s_player_paused = { "Player paused", pause_player, resume_player, NULL };

/* The speaker first: that ends the music of the web desktop. */
static const app_resource_t *const s_audio_parts[] = { &speaker_part.for_apps, &s_player_paused, NULL };

const app_resource_t audio_paused = { "Audio paused", resource_chain_acquire, resource_chain_release,
                                      (void *)s_audio_parts };

/* ---------------------------------------------------------------- network */

/* In log lines and refusals: "Wi-Fi stayed off after the open app: ...". */
static constexpr const char *HOLDER = "the open app";

/* The same question for both: the page of Evil Portal needs the link as much as its access point needs Wi-Fi. */
static constexpr AnnouncedPause s_web_desktop(&web_link_gate, HOLDER, &wifi_may_pause, tell_desktop_it_pauses,
                                              &web_link_dropped);
static constexpr AnnouncedPause s_wifi(&wifi_gate, HOLDER, &wifi_may_pause, tell_desktop_wifi_pauses,
                                       &wifi_web_link_dropped);

const app_resource_t web_desktop_paused = s_web_desktop.as_resource("Web desktop paused");
const app_resource_t wifi_paused = s_wifi.as_resource("Wi-Fi paused");

/* ---------------------------------------------------------------- all of them */

/* Scans and music tell the web desktop how they ended, and the web desktop needs Wi-Fi. */
const ServicePause SERVICE_PAUSES[SERVICE_PAUSE_COUNT] = {
    { Service::BackgroundScans, "background_scans", nullptr, &background_scans_paused, {} },
    { Service::Audio, "audio", nullptr, &audio_paused, { &speaker_part.for_apps, &speaker_part.for_apps_if_free } },
    { Service::WebDesktop, "web_desktop", &wifi_may_pause, &web_desktop_paused, {} },
    { Service::WiFi, "wifi", &wifi_may_pause, &wifi_paused, { &wifi_required } },
};
