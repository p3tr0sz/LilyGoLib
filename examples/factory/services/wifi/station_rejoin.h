/**
 * @file  station_rejoin.h
 * @brief The rejoin part of the Wi-Fi runner: when Wi-Fi comes up, rejoin the newest saved
 *        network. The first time always, as boot always has. After a pause, only if the station
 *        was on a network or joining one when the pause began, so a user who turned Wi-Fi off
 *        (quick settings, the WiFi app) still has it off afterwards.
 *
 * That choice is the part's own state, made at each release and used by the next acquire.
 * Releasing does not leave the network (the radio part goes off right after it), so it never
 * reads as the user turning Wi-Fi off.
 *
 *   static station_rejoin_t rejoin = STATION_REJOIN_INIT(hw_wifi_autoconnect, station_on_network);
 *   const app_resource_t wifi_rejoin = { "Wi-Fi rejoin", station_rejoin_acquire,
 *                                        station_rejoin_release, &rejoin };
 */
#pragma once

#include "core/lifecycle/app_resource.h"

typedef struct {
    void (*join)(void);          /* rejoin the newest saved network */
    bool (*on_network)(void);    /* connected, or joining: asked to join and not turned off since */
    bool rejoin;                 /* what the next acquire does: true until the first release */
} station_rejoin_t;

#define STATION_REJOIN_INIT(join, on_network) { (join), (on_network), true }

/* `self->context` is a station_rejoin_t. Rejoins when it should; never fails. */
bool station_rejoin_acquire(const app_resource_t *self, resource_error_t *error);
/* Remembers whether the station was on a network, for the next acquire. */
void station_rejoin_release(const app_resource_t *self);
