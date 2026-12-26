/**
 * @file  service_pauses.h
 * @brief The services an app can pause while it is open, each as a resource: acquire pauses it and may refuse, release
 *        starts it again. UI thread.
 */
#pragma once

#include "../app_resource.h"

/* Scans of the desktop, Sentinel and Wardrive (services/background_scans/). */
extern const app_resource_t background_scans_paused;

/* Every sound: the music of the web desktop ends, short sounds are refused, and the player task with its 16 KB stack is
 * gone (platform/audio_pause.h). Takes the speaker, so an app that plays itself must not pause it. */
extern const app_resource_t audio_paused;
