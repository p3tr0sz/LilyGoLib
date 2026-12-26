/**
 * @file  service_pauses.cpp
 * @brief The services an app can pause (service_pauses.h).
 */
#include "service_pauses.h"

#include "../platform/audio_pause.h"
#include "../resource_chain.h"
#include "../watch_parts.h"
#include "services/background_scans/background_scans.h"

/* ---------------------------------------------------------------- background scans */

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
