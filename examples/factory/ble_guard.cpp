/**
 * @file      ble_guard.cpp
 * @brief     Start the NimBLE stack only when internal RAM can hold it.
 */
#include "ble_guard.h"

#include <stdarg.h>
#include <stdio.h>

#if defined(ARDUINO) && __has_include(<NimBLEDevice.h>)
#include <NimBLEDevice.h>
#include <esp_heap_caps.h>
#include "lifecycle/lifecycle_log.h"

/* What the controller and the NimBLE host task take from internal RAM on start
 * (the host's pools are in PSRAM: CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL),
 * with headroom: below this the controller's own allocations run dry and it
 * asserts (an internal abort / reboot) instead of failing, so we must refuse
 * *before* NimBLEDevice::init() rather than rely on its return.
 *
 * INTERIM values, NOT yet tuned on hardware. A T-Watch Ultra crash-rebooted opening
 * the BLE scanner with ~13.8 KB largest internal free — the old 12 KB largest floor
 * let it through — so the floors, the largest one especially, are raised and kept
 * deliberately high. These MUST be set from the device's "ble: started: free_internal=…
 * largest_internal=… largest_dma=…" line (Step 16); err high, because too low is a
 * reboot, not a clean refusal. The controller allocates from DMA-capable internal RAM,
 * so a DMA-largest floor is checked too. */
#define BLE_MIN_FREE_INTERNAL      (40 * 1024)
#define BLE_MIN_LARGEST_INTERNAL   (20 * 1024)
#define BLE_MIN_LARGEST_DMA        (12 * 1024)

static uint32_t s_generation = 0;

/* "ble: …" on the lifecycle log: serial, and the web desktop's log (GET /api/logs), so the
 * stack's real cost can be read without a USB cable. */
static void ble_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void ble_log(const char *format, ...)
{
    char line[112] = "ble: ";
    va_list args;
    va_start(args, format);
    vsnprintf(line + 5, sizeof(line) - 5, format, args);
    va_end(args);
    lifecycle_log(line);
}

uint32_t ble_stack_generation(void)
{
    return s_generation;
}

bool ble_stack_begin(const char *name, char *why, size_t why_len)
{
    if (NimBLEDevice::isInitialized()) return true;

    const size_t free_int = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const size_t big_int  = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const size_t big_dma  = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    ble_log("start '%s': free_internal=%u largest_internal=%u largest_dma=%u",
            name, (unsigned)free_int, (unsigned)big_int, (unsigned)big_dma);

    if (free_int < BLE_MIN_FREE_INTERNAL || big_int < BLE_MIN_LARGEST_INTERNAL ||
            big_dma < BLE_MIN_LARGEST_DMA) {
        if (why && why_len) {
            snprintf(why, why_len, "Not enough memory for Bluetooth (%u KB free).",
                     (unsigned)(free_int / 1024));
        }
        ble_log("refused: needs %u free / %u contiguous / %u dma internal",
                (unsigned)BLE_MIN_FREE_INTERNAL, (unsigned)BLE_MIN_LARGEST_INTERNAL,
                (unsigned)BLE_MIN_LARGEST_DMA);
        return false;
    }

    if (!NimBLEDevice::init(name)) {
        if (why && why_len) snprintf(why, why_len, "Bluetooth failed to start.");
        ble_log("init failed: free_internal=%u",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        return false;
    }
    s_generation++;
    ble_log("started: free_internal=%u largest_internal=%u largest_dma=%u",
            (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
    return true;
}

void ble_stack_end(void)
{
    if (!NimBLEDevice::isInitialized()) return;
    NimBLEDevice::deinit(true);
    ble_log("stopped: free_internal=%u largest_internal=%u",
            (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

#else

bool ble_stack_begin(const char *name, char *why, size_t why_len)
{
    (void)name;
    if (why && why_len) snprintf(why, why_len, "Bluetooth is not available.");
    return false;
}

void ble_stack_end(void) {}

uint32_t ble_stack_generation(void)
{
    return 0;
}

#endif
