/**
 * @file  memory_esp.cpp
 * @brief The watch's internal RAM, and its failed allocations through the heap's own callback.
 *
 * In the installed ESP-IDF 4.4 a plain malloc() or new reports only after both the preferred and the other kind
 * of memory failed (heap_caps_malloc_default), so those entries are real failures. Code that asks by capability
 * and then falls back (heap_caps_malloc, then malloc) still shows its first try.
 */
#ifdef ARDUINO

#include "../memory_platform.h"
#include "core/memory/memory_probe.h"
#include "core/memory/memory_room.h"

#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_spi_flash.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <cstdlib>

static FailureRing *s_ring = nullptr;
/* This task is trying whether a block fits: a no is an answer, not a failure to report. */
static thread_local bool s_trying = false;

internal_ram_t internal_ram_now(void)
{
    internal_ram_t ram;
    ram.free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    ram.largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return ram;
}

void *memory_trial_block(MemoryKind kind, size_t bytes)
{
    s_trying = true;
    void *const block = kind == MemoryKind::kPsram ? heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                                                   : malloc(bytes);
    s_trying = false;
    return block;
}

/* malloc() works while flash is being written and code in flash cannot run; the ring's code is in flash, so
 * a failure in that short time is let go rather than costing internal RAM for good. */
static void IRAM_ATTR on_allocation_failed(size_t size, uint32_t caps, const char *function)
{
    if (s_trying || !spi_flash_cache_enabled()) return;
    const bool in_task = !xPortInIsrContext() && xTaskGetCurrentTaskHandle();
    s_ring->record(size, caps, function, in_task ? pcTaskGetName(nullptr) : "(none)",
                   (uint32_t)(esp_timer_get_time() / 1000));
}

void memory_platform_watch_failures(FailureRing &ring)
{
    s_ring = &ring;
    heap_caps_register_failed_alloc_callback(on_allocation_failed);
}

#endif /* ARDUINO */
