/**
 * @file  memory_probe.h
 * @brief How much internal RAM is free right now.
 *
 * Internal RAM is what the Bluetooth controller, Wi-Fi and every task stack need; PSRAM can't
 * stand in for it. `largest` matters as much as `free`: the controller wants contiguous blocks.
 * Implemented per platform: platform/lifecycle_platform_esp.cpp (the watch), platform/lifecycle_platform_sim.cpp
 * (the simulator); the host tests link a fake.
 */
#pragma once

#include <stddef.h>

typedef struct {
    size_t free;      /* bytes free in internal 8-bit RAM */
    size_t largest;   /* the largest free block, bytes */
} internal_ram_t;

internal_ram_t internal_ram_now(void);
