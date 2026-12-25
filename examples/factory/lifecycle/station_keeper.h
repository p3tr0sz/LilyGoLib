/**
 * @file  station_keeper.h
 * @brief Puts the station back on its network when it drops off while it should be on one.
 *
 * The core's own reconnect is off (it would fight a Wi-Fi pause), and the rejoin part of the
 * Wi-Fi runner only joins when Wi-Fi starts. Nothing rejoined after a drop in between: light
 * sleep with the screen off, the router letting go, a weak signal. The keeper is polled from the
 * main loop and joins again once the station has been off for a short grace time, then at most
 * once per retry time.
 *
 *   static station_keeper_t keeper = STATION_KEEPER_INIT(should_be_on, connected, join, 5000, 15000);
 *   station_keeper_poll(&keeper, millis());
 */
#pragma once

#include <stdint.h>

typedef struct {
    bool (*should_be_on)(void);     /* the station is meant to be on a network right now */
    bool (*connected)(void);
    void (*join)(void);             /* rejoin the newest saved network */
    uint32_t grace_ms;              /* off for this long before the first join: a join in progress finishes */
    uint32_t retry_ms;              /* between joins */
    bool down;                      /* seen off the network, and since when */
    uint32_t down_since_ms;
    bool tried;                     /* joined since it went down, and when */
    uint32_t tried_ms;
} station_keeper_t;

#define STATION_KEEPER_INIT(should_be_on, connected, join, grace_ms, retry_ms) \
    { (should_be_on), (connected), (join), (grace_ms), (retry_ms), false, 0, false, 0 }

/* Main loop. true: it asked for a join this time. */
bool station_keeper_poll(station_keeper_t *keeper, uint32_t now_ms);
