/**
 * @file  resource_gate.cpp
 * @brief A resource that runs while wanted and not hushed (resource_gate.h).
 */
#include "resource_gate.h"

#include "lifecycle_log.h"

#include <stdio.h>
#include <string.h>

static const char *runner_name(const resource_gate_t *gate)
{
    return gate->runner->name;
}

static bool refuse_busy(const resource_gate_t *gate, resource_error_t *error)
{
    resource_error_set(error, "%s is busy.", runner_name(gate));
    return false;
}

/* Starts the runner unless it runs. A runner that fails without saying why "couldn't start". */
static bool start_runner(resource_gate_t *gate, resource_error_t *error)
{
    if (gate->running) return true;
    resource_error_t ignored;
    resource_error_t *why = error ? error : &ignored;
    resource_error_clear(why);
    const app_resource_t *runner = gate->runner;
    if (!runner->acquire(runner, why)) {
        if (!why->message[0]) resource_error_set(why, "%s couldn't start.", runner->name);
        return false;
    }
    gate->running = true;
    return true;
}

static void stop_runner(resource_gate_t *gate)
{
    if (!gate->running) return;
    gate->running = false;             /* first, so a release that re-enters finds it stopped */
    gate->runner->release(gate->runner);
}

static void stop_if_unheld(resource_gate_t *gate)
{
    if (gate->wanted == 0 && gate->required == 0) stop_runner(gate);
}

bool resource_gate_want(resource_gate_t *gate, resource_error_t *error)
{
    if (gate->wanted == UINT8_MAX) return refuse_busy(gate, error);
    if (!resource_gate_hushed_by(gate) && !start_runner(gate, error)) return false;
    gate->wanted++;
    resource_error_clear(error);
    return true;
}

void resource_gate_unwant(resource_gate_t *gate)
{
    if (gate->wanted == 0) return;
    gate->wanted--;
    stop_if_unheld(gate);
}

bool resource_gate_require(resource_gate_t *gate, resource_error_t *error)
{
    if (gate->required == UINT8_MAX) return refuse_busy(gate, error);
    const char *by = resource_gate_hushed_by(gate);
    if (by) {
        resource_error_set(error, "%s is paused while %s is on.", runner_name(gate), by);
        return false;
    }
    if (!start_runner(gate, error)) return false;
    gate->required++;
    resource_error_clear(error);
    return true;
}

void resource_gate_unrequire(resource_gate_t *gate)
{
    if (gate->required == 0) return;
    gate->required--;
    stop_if_unheld(gate);
}

static const char **free_hush_slot(resource_gate_t *gate)
{
    for (const char *&slot : gate->hushed_by) {
        if (!slot) return &slot;
    }
    return NULL;
}

static const char **hush_slot_of(resource_gate_t *gate, const char *by)
{
    for (const char *&slot : gate->hushed_by) {
        if (slot && strcmp(slot, by) == 0) return &slot;
    }
    return NULL;
}

bool resource_gate_hush(resource_gate_t *gate, const char *by, resource_error_t *error)
{
    if (!by) by = "";
    if (gate->required > 0) {
        resource_error_set(error, "%s is in use; it can't pause for %s.", runner_name(gate), by);
        return false;
    }
    const char **slot = free_hush_slot(gate);
    if (!slot) {
        resource_error_set(error, "%s is paused too many times.", runner_name(gate));
        return false;
    }
    *slot = by;                        /* before the stop, so a re-entering want finds it hushed */
    stop_runner(gate);
    resource_error_clear(error);
    return true;
}

void resource_gate_unhush(resource_gate_t *gate, const char *by)
{
    if (!by) by = "";
    const char **slot = hush_slot_of(gate, by);
    if (!slot) return;
    *slot = NULL;
    if (resource_gate_hushed_by(gate) || gate->wanted == 0) return;
    resource_error_t why;
    if (start_runner(gate, &why)) return;
    char line[160];
    snprintf(line, sizeof(line), "%s stayed off after %s: %s", runner_name(gate), by, why.message);
    lifecycle_log(line);
}

bool resource_gate_running(const resource_gate_t *gate)
{
    return gate->running;
}

uint8_t resource_gate_hushes(const resource_gate_t *gate)
{
    uint8_t hushes = 0;
    for (const char *slot : gate->hushed_by) hushes += slot != NULL;
    return hushes;
}

const char *resource_gate_hushed_by(const resource_gate_t *gate)
{
    for (const char *slot : gate->hushed_by) {
        if (slot) return slot;
    }
    return NULL;
}

/* ---------------------------------------------------------------- the kinds as resources */

static resource_gate_t *gate_of(const app_resource_t *self)
{
    return (resource_gate_t *)self->context;
}

bool resource_gate_want_acquire(const app_resource_t *self, resource_error_t *error)
{
    return resource_gate_want(gate_of(self), error);
}

void resource_gate_want_release(const app_resource_t *self)
{
    resource_gate_unwant(gate_of(self));
}

bool resource_gate_require_acquire(const app_resource_t *self, resource_error_t *error)
{
    return resource_gate_require(gate_of(self), error);
}

void resource_gate_require_release(const app_resource_t *self)
{
    resource_gate_unrequire(gate_of(self));
}

bool resource_gate_hush_acquire(const app_resource_t *self, resource_error_t *error)
{
    return resource_gate_hush(gate_of(self), self->name, error);
}

void resource_gate_hush_release(const app_resource_t *self)
{
    resource_gate_unhush(gate_of(self), self->name);
}
