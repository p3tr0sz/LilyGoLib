/**
 * @file  lifecycle_platform_esp.cpp
 * @brief What the lifecycle blocks need from the watch: internal RAM and the log.
 */
#ifdef ARDUINO

#include "../lifecycle_log.h"
#include "../memory_probe.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_internal.h"
#endif

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <stdio.h>

internal_ram_t internal_ram_now(void)
{
    internal_ram_t ram;
    ram.free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    ram.largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return ram;
}

void lifecycle_log(const char *line)
{
    /* Lifecycle events (app open/close, Wi-Fi pause, "ble: started …") are informational.
     * The web desktop's GET /api/logs keeps every line regardless of the serial level; on
     * serial they show at the IDF console's level. They were ESP_LOGE during bring-up so they
     * appeared without raising the log level — Step 16 drops them to info now the device run
     * is done, so they stop masquerading as errors. */
    ESP_LOGI("lifecycle", "%s", line);
#if defined(LILYGO_DISP_PERF)
    printf("[LIFE] %s\n", line);     /* measuring builds: on serial at any log level */
#endif
#if FACTORY_WEB
    web_log_add(line);
#endif
}

#endif /* ARDUINO */
