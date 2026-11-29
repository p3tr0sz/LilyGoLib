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

internal_ram_t internal_ram_now(void)
{
    internal_ram_t ram;
    ram.free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    ram.largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return ram;
}

void lifecycle_log(const char *line)
{
    /* Error level: the only one the USB console shows in this build (Step 16 lowers it). */
    ESP_LOGE("lifecycle", "%s", line);
#if FACTORY_WEB
    web_log_add(line);
#endif
}

#endif /* ARDUINO */
