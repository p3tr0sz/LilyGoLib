/**
 * @file  service_pauses.h
 * @brief The services an app can pause while it is open, each as a resource: acquire pauses it and may refuse, release
 *        starts it again. Apps choose them through PausedServices (core/lifecycle/paused_services.h). UI thread.
 */
#pragma once

#include "core/lifecycle/app_resource.h"

/* Scans of the desktop, Sentinel and Wardrive (services/background_scans/). */
extern const app_resource_t background_scans_paused;

/* Every sound: the music of the web desktop ends, short sounds are refused, and the player task with its 16 KB stack is
 * gone (services/audio/audio_pause.h). Takes the speaker, so an app that plays itself must not pause it. */
extern const app_resource_t audio_paused;

/* The web desktop alone goes off the network, and Wi-Fi stays for the app (web_link_gate.h). Running transfers end; a
 * firmware update does not, and neither does a Wi-Fi tool that holds the radio: the pause is refused then. */
extern const app_resource_t web_desktop_paused;

/* Wi-Fi, and the web desktop with it, as for a Bluetooth app. */
extern const app_resource_t wifi_paused;
