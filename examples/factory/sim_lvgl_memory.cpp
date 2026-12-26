/**
 * @file  sim_lvgl_memory.cpp
 * @brief LVGL's memory in the simulator: the simulated PSRAM, as LV_Helper_v9.cpp gives it ps_malloc() on the watch. So
 *        LVGL runs out here when it would there, and not when a pool of its own is full.
 *
 * The functions are those that LV_USE_STDLIB_MALLOC=LV_STDLIB_CUSTOM leaves to the program. Build settings without it
 * (platformio.ini) still give LVGL its own pool.
 */
#ifndef ARDUINO

#include "lvgl.h"

#if LV_USE_STDLIB_MALLOC == LV_STDLIB_CUSTOM

/* Not services/memory/memory.h: the watch has that too, and what is behind these two is only in the simulator. LVGL must
 * take from the very figures that the apps' buffers take from, and the service itself may not know LVGL. */
#include "services/memory/sim/sim_ram.h"
#include "services/memory/sim_psram_blocks.h"

static SimPsramBlocks s_blocks{sim_psram()};

extern "C" {

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}

void *lv_malloc_core(size_t size) { return s_blocks.take(size); }
void *lv_realloc_core(void *block, size_t size) { return s_blocks.resize(block, size); }
void lv_free_core(void *block) { s_blocks.give_back(block); }

/* There are no pools to add. */
lv_mem_pool_t lv_mem_add_pool(void *, size_t) { return nullptr; }
void lv_mem_remove_pool(lv_mem_pool_t) {}

/* For tests (tools/sim_lvgl_use.c). What others took of the PSRAM is neither free nor used here. */
void lv_mem_monitor_core(lv_mem_monitor_t *monitor)
{
    monitor->free_size = sim_psram().free();
    monitor->free_biggest_size = sim_psram().largest();
    monitor->used_cnt = s_blocks.count();
    monitor->total_size = monitor->free_size + s_blocks.bytes();
}

lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }

}   // extern "C"

#endif /* LV_STDLIB_CUSTOM */
#endif /* !ARDUINO */
