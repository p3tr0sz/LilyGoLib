/**
 * @file  resource_counter.h
 * @brief A shared resource: brings its inner resource up for the first holder and down after the
 *        last, so an app and a web tool can hold Bluetooth at the same time.
 *
 *   static resource_counter_t ble_counter = { &bluetooth_stack, {0} };
 *   const app_resource_t bluetooth = { "Bluetooth", resource_counter_acquire,
 *                                      resource_counter_release, &ble_counter };
 */
#pragma once

#include "app_resource.h"

#include <atomic>
#include <stdint.h>

typedef struct {
    const app_resource_t *inner;   /* brought up by the first holder, down by the last */
    /* Atomic only so the simulator dev hook's reader (resource_counter_holders, on the web/UI
     * thread) does not data-race a scan task's acquire/release. Relaxed is enough: the single-writer
     * acquire/release logic is serialised elsewhere by locked_resource, not by this field. */
    std::atomic<uint8_t> holders;
} resource_counter_t;

/* `self->context` is a resource_counter_t. A failed inner acquire adds no holder. */
bool resource_counter_acquire(const app_resource_t *self, resource_error_t *error);

/* A release with no holder does nothing. */
void resource_counter_release(const app_resource_t *self);

uint8_t resource_counter_holders(const app_resource_t *self);
