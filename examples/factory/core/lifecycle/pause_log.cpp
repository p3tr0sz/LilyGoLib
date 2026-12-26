/**
 * @file  pause_log.cpp
 * @brief Writes the pause of a gate and its end to the log (pause_log.h).
 */
#include "pause_log.h"

#include "lifecycle_log.h"
#include "open_app_lease.h"

#include <stdio.h>

static PauseLog *log_of(const app_resource_t *self)
{
    return static_cast<PauseLog *>(self->context);
}

bool pause_log_back(const app_resource_t *self, resource_error_t *error)
{
    (void)error;
    PauseLog *log = log_of(self);
    if (!log->paused_for[0]) return true;
    char line[80];
    snprintf(line, sizeof(line), "%s: back after '%s'", log->what, log->paused_for);
    lifecycle_log(line);
    log->paused_for[0] = '\0';
    return true;
}

void pause_log_stopping(const app_resource_t *self)
{
    PauseLog *log = log_of(self);
    const char *by = resource_gate_hushed_by(log->gate);
    if (!by) return;
    const char *app = open_app_lease_app();
    snprintf(log->paused_for, sizeof(log->paused_for), "%s", app[0] ? app : by);
    char line[96];
    snprintf(line, sizeof(line), "%s: paused for '%s' (%s)", log->what, log->paused_for, by);
    lifecycle_log(line);
}
