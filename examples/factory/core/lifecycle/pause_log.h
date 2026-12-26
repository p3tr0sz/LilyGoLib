/**
 * @file  pause_log.h
 * @brief Writes to the log when a hush stops what a gate runs, and when it is back after that:
 *
 *   wifi: paused for 'BLE Scanner' (Bluetooth)
 *   wifi: back after 'BLE Scanner'
 *
 * Goes last in the chain of the gate's runner, so it is the first one down. Stopping because nobody wants it is no
 * pause: nothing is said. UI thread.
 */
#pragma once

#include "resource_gate.h"

struct PauseLog {
    const char *what;                   /* "wifi" */
    const resource_gate_t *gate;
    char paused_for[32];                /* until the runner is back */
};

/* `self->context` is the PauseLog. */
bool pause_log_back(const app_resource_t *self, resource_error_t *error);
void pause_log_stopping(const app_resource_t *self);
