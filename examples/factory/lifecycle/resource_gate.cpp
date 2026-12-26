/**
 * @file  resource_gate.cpp
 * @brief A resource that runs while wanted and not hushed (resource_gate.h).
 */
#include "resource_gate.h"

#include "lifecycle_log.h"

#include <string.h>
#include <string>

static const char *runner_name(const resource_gate_t *gate)
{
    return gate->runner->name;
}

static bool refuse_busy(const resource_gate_t *gate, resource_error_t *error)
{
    resource_error_set(error, "%s is busy.", runner_name(gate));
    return false;
}

static void log_runner(const resource_gate_t *gate, const std::string &what)
{
    lifecycle_log((runner_name(gate) + what).c_str());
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
    if (gate->is_failure_logged) log_runner(gate, " is back.");
    gate->is_failure_logged = false;
    return true;
}

/* For the soft wants, which wait when it does not start. */
static void start_for_wants(resource_gate_t *gate, const std::string &after)
{
    resource_error_t why;
    if (start_runner(gate, &why) || gate->is_failure_logged) return;
    gate->is_failure_logged = true;
    log_runner(gate, " stayed off" + after + ": " + why.message);
}

static void stop_runner(resource_gate_t *gate)
{
    if (!gate->running) return;
    gate->running = false;             /* first, so a release that re-enters finds it stopped */
    gate->runner->release(gate->runner);
}

static void stop_if_unheld(resource_gate_t *gate)
{
    if (gate->wanted > 0 || gate->required > 0) return;
    gate->is_failure_logged = false;
    stop_runner(gate);
}

bool resource_gate_want(resource_gate_t *gate, resource_error_t *error)
{
    if (gate->wanted == UINT8_MAX) return refuse_busy(gate, error);
    gate->wanted++;
    if (!resource_gate_hushed_by(gate)) start_for_wants(gate, "");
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
    gate->is_failure_logged = false;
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
    start_for_wants(gate, std::string(" after ") + by);
}

static bool is_wanted_but_down(const resource_gate_t *gate)
{
    return gate->wanted > 0 && !gate->running && !resource_gate_hushed_by(gate);
}

void resource_gate_retry(resource_gate_t *gate, uint32_t now_ms)
{
    if (!is_wanted_but_down(gate)) {
        gate->is_waiting_to_retry = false;
        return;
    }
    if (!gate->is_waiting_to_retry) {
        gate->is_waiting_to_retry = true;
        gate->waiting_since_ms = now_ms;
    }
    /* An unsigned difference: correct when the millisecond clock starts again at 0. */
    if (now_ms - gate->waiting_since_ms < RESOURCE_GATE_RETRY_MS) return;
    gate->waiting_since_ms = now_ms;
    start_for_wants(gate, "");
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
