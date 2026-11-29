/**
 * @file      ble_guard.h
 * @brief     Start the NimBLE stack only when internal RAM can hold it.
 *
 * The ESP32-S3 Bluetooth controller takes its memory from internal RAM and
 * asserts (watchdog reboot) instead of failing when an allocation comes back
 * empty. Every NimBLEDevice::init() in the factory app goes through
 * ble_stack_begin(), which checks internal RAM first and refuses with a reason
 * the app can show, so a short heap is a message rather than a restart.
 */
#pragma once

#include <stddef.h>

#include <stdint.h>

/* Initialise NimBLE as `name` (no-op when it already runs). On refusal or
 * failure returns false and, when `why` is given, a one-line reason. */
bool ble_stack_begin(const char *name, char *why = NULL, size_t why_len = 0);

/* Stop the stack and give its memory back; NimBLE deletes the GATT server and
 * every service with it. Called only by the shared Bluetooth resource
 * (lifecycle/resources/bluetooth_resource.h) when its last holder lets go. */
void ble_stack_end(void);

/* Counts the starts: a GATT object kept from an earlier generation was deleted
 * with that stack and must be rebuilt, not reused. */
uint32_t ble_stack_generation(void);
