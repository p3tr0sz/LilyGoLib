/**
 * @file  stop_first.h
 * @brief A resource that only checks: refused while someone else holds what the parts after it
 *        need ("Stop Wi-Fi Sniffer first."), and nothing to give back. It goes in a chain in front
 *        of the part it protects, so that part never starts while the holder runs:
 *
 *   static const stop_first_t s_wifi_tools = { wifi_tool_holder };
 *   static const app_resource_t wifi_tools_stopped = { "Wi-Fi tools", stop_first_acquire,
 *                                                      stop_first_release, (void *)&s_wifi_tools };
 *   static const app_resource_t *const parts[] = { &wifi_tools_stopped, &wifi_hushed, NULL };
 */
#pragma once

#include "app_resource.h"

typedef struct {
    const char *(*holder)(void);      /* who has to stop first ("Wi-Fi Sniffer"), or NULL */
} stop_first_t;

/* true while `holder()` names nobody (NULL or ""); otherwise false: "Stop <holder> first."
 * `self->context` is the stop_first_t. */
bool stop_first_acquire(const app_resource_t *self, resource_error_t *error);

/* Nothing was taken: does nothing. */
void stop_first_release(const app_resource_t *self);
