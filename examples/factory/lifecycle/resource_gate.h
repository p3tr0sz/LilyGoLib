/**
 * @file  resource_gate.h
 * @brief A resource that runs while someone wants it and nobody hushes it: Wi-Fi runs while boot
 *        and the web desktop want it, and stops while Bluetooth hushes it.
 *
 * Three kinds of holder, each with its own pair of functions:
 *   want / unwant         soft, counted: the runner runs when it can and waits while hushed.
 *   require / unrequire   hard, counted: the runner runs for as long as it is held, so it is
 *                         refused while hushed ("Wi-Fi is paused while Bluetooth is on.").
 *   hush / unhush         named: the runner stays stopped while held; refused while something
 *                         requires the gate, so a hard holder never sees its runner stop.
 *
 * The runner (a resource; for Wi-Fi a resource_chain) is up while the gate is wanted or required
 * and not hushed. A want or require that has to start it fails, changing nothing, when it can't
 * start. When it can't come back after the last unhush, the soft wants keep waiting (the reason is
 * logged) and the next want or require tries again. Every call runs on the UI thread.
 *
 * Each kind is also a resource (context = the gate), for app lists and chains; a hush resource
 * hushes in its own name:
 *
 *   static resource_gate_t wifi_gate = RESOURCE_GATE_INIT(&wifi_runner);
 *   const app_resource_t wifi_wanted = { "Wi-Fi", resource_gate_want_acquire,
 *                                        resource_gate_want_release, &wifi_gate };
 *   const app_resource_t wifi_hushed_by_bluetooth = { "Bluetooth", resource_gate_hush_acquire,
 *                                                     resource_gate_hush_release, &wifi_gate };
 */
#pragma once

#include "app_resource.h"

#include <stdint.h>

#define RESOURCE_GATE_HUSHERS 4                       /* hushes held at the same time */

typedef struct {
    const app_resource_t *runner;                     /* up while held and not hushed */
    uint8_t wanted;                                   /* soft holders */
    uint8_t required;                                 /* hard holders */
    const char *hushed_by[RESOURCE_GATE_HUSHERS];     /* who keeps it quiet; NULL = a free slot */
    bool running;
} resource_gate_t;

#define RESOURCE_GATE_INIT(runner) { (runner), 0, 0, { NULL }, false }

/* Counts a want and starts the runner unless the gate is hushed. false only when the runner
 * fails to start: nothing is counted and error says why. */
bool resource_gate_want(resource_gate_t *gate, resource_error_t *error);
/* Drops one want; the last holder stops the runner. Without a want it does nothing. */
void resource_gate_unwant(resource_gate_t *gate);

/* Counts a requirement and makes sure the runner is up. false while hushed (naming who hushes
 * it) or when the runner fails to start; nothing is counted then. */
bool resource_gate_require(resource_gate_t *gate, resource_error_t *error);
void resource_gate_unrequire(resource_gate_t *gate);

/* Stops the runner and keeps it stopped until the hush is given back; `by` ("Bluetooth") names
 * the holder in reasons and gives the hush back. false while something requires the gate. */
bool resource_gate_hush(resource_gate_t *gate, const char *by, resource_error_t *error);
/* Gives back one hush made in that name; after the last one the runner comes back for the
 * waiting wants. A name that holds no hush does nothing. */
void resource_gate_unhush(resource_gate_t *gate, const char *by);

bool resource_gate_running(const resource_gate_t *gate);
uint8_t resource_gate_hushes(const resource_gate_t *gate);
/* Who keeps the gate quiet ("Bluetooth"), or NULL when nothing does. */
const char *resource_gate_hushed_by(const resource_gate_t *gate);

/* The three kinds as resources: `self->context` is the gate. */
bool resource_gate_want_acquire(const app_resource_t *self, resource_error_t *error);
void resource_gate_want_release(const app_resource_t *self);
bool resource_gate_require_acquire(const app_resource_t *self, resource_error_t *error);
void resource_gate_require_release(const app_resource_t *self);
/* Hushes in the resource's own name (`self->name`). */
bool resource_gate_hush_acquire(const app_resource_t *self, resource_error_t *error);
void resource_gate_hush_release(const app_resource_t *self);
