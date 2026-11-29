/**
 * @file  locked_resource.h
 * @brief A resource that may be acquired and released from more than one thread: its inner
 *        resource runs inside a lock.
 *
 * Most resources live on the UI thread. The Bluetooth stack doesn't: watch apps take it there
 * (their lease), but the web desktop's BLE scans and Sentinel take it from their own tasks — and
 * when the web server is off, nothing on the UI thread would serve a web_ui_run hand-off. Wrapping
 * the shared counter keeps its check-and-count and the stack's start/stop in one piece:
 *
 *   static locked_resource_t lock = { &counted_stack, stack_lock, stack_unlock };
 *   const app_resource_t bluetooth_stack = { "Bluetooth", locked_resource_acquire,
 *                                            locked_resource_release, &lock };
 *
 * The inner resource must not acquire or release this same resource again (no re-entry).
 */
#pragma once

#include "app_resource.h"

typedef struct {
    const app_resource_t *inner;
    void (*lock)(void);
    void (*unlock)(void);
} locked_resource_t;

/* `self->context` is a locked_resource_t. */
bool locked_resource_acquire(const app_resource_t *self, resource_error_t *error);
void locked_resource_release(const app_resource_t *self);
