/**
 * @file  saved_want.h
 * @brief A switch the user turns: while it is on it holds its wants (soft wants on a gate), off
 *        gives them back, and its state is saved for the next boot. The Wi-Fi switch (the quick
 *        settings tile, the WiFi app's own switch) is one: off gives back only the switch's want,
 *        so Wi-Fi stops once nothing else wants it.
 *
 *   static saved_want_t s_switch = SAVED_WANT_INIT("the Wi-Fi switch", wifi_wanted_list, load, save);
 *
 * A want that can't be taken is logged; the switch still reads on and the next turn on tries again. A want on
 * a gate is always taken, and waits until its runner starts. Joining or leaving a network stays with the caller. UI thread.
 */
#pragma once

#include "app_lease.h"

typedef struct {
    const char *holder;                    /* "Wi-Fi switch", for the log */
    const app_resource_t *const *wants;    /* what it holds while on */
    bool (*load)(bool *on);                /* the saved state; false when never saved */
    void (*save)(bool on);
    bool on;
    app_lease_t lease;
} saved_want_t;

#define SAVED_WANT_INIT(holder, wants, load, save) { (holder), (wants), (load), (save), false, APP_LEASE_EMPTY }

/* Boot: on unless saved off; never saved reads as on (as before there was a switch). Doesn't
 * save. */
void saved_want_restore(saved_want_t *sw);

/* Saves on, and takes the wants unless they are held. */
void saved_want_turn_on(saved_want_t *sw);

/* Saves off, and gives the wants back. */
void saved_want_turn_off(saved_want_t *sw);

bool saved_want_is_on(const saved_want_t *sw);
