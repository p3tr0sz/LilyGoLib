/**
 * @file  bluetooth_resource.h
 * @brief Bluetooth as a resource: the NimBLE stack and the controller, brought up for the first
 *        holder and down after the last.
 *
 * - bluetooth_stack_resource: the shared stack itself. The web desktop's BLE tools hold it
 *   directly, keeping Wi-Fi (they need both radios), behind ble_guard's internal-RAM check.
 * - bluetooth_resource: what a Bluetooth watch app holds — the stack, composed (resource_chain)
 *   with what must happen first (the split coexistence policy: Wi-Fi yields to a Bluetooth
 *   watch app; added with the Wi-Fi gate).
 * - bluetooth_app_resources: the list a Bluetooth watch app puts in app_t.resources.
 */
#pragma once

#include "../app_resource.h"

#include <stddef.h>

extern const app_resource_t bluetooth_stack_resource;
extern const app_resource_t bluetooth_resource;
extern const app_resource_t *const bluetooth_app_resources[];

/* The watch's one Bluetooth name, "T-Watch-Ultra-4F2A1C" (board + the MAC's last three bytes):
 * the stack starts with it, and BLE HID advertises it. */
void bluetooth_device_name(char *out, size_t len);

/* The stack's hardware half, without the counter: lifecycle/resources/bluetooth_stack_esp.cpp on
 * the watch (ble_guard), bluetooth_stack_sim.cpp in the simulator. Use bluetooth_stack_resource. */
extern const app_resource_t bluetooth_stack_hardware;
